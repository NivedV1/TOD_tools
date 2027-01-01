class camera_sound_ctrl : public Scriptbaked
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

	//  Purpose: poll one entity property word as a float via the
	//  @0x869E80 thunk (Script->PollPropertyWord_869E80(node, id,
	//  &out)); out zeroed first (camera_system PollWord precedent;
	//  native passes an uninitialized stack slot).
	static void PollFloat_869E80(Node* node, uint32_t propertyIndex, float& out)
	{
		out = 0.0f;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll one entity property word via @0x869E80 (see
	//  PollFloat_869E80); out zeroed first.
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: poll a Node*-valued property (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it as a Node*.
	static Node* PollPropNode_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return (Node*)(uintptr_t)word;
	}

	//  Purpose: poll one property word via @0x86A6A0 into a
	//  zero-initialised out word (native passes a stack slot).
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: poll one property float via @0x86A6A0.
	static void PollFloat_86A6A0(Node* node, int propertyId, float& out)
	{
		out = 0.0f;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}

	//  Purpose: write one property word via @0x86A6C0
	//  (CallPropertySetter(propertyId, &value)); null node is a
	//  port-side guard (native dereferences directly).
	static void SetProp_86A6C0(Node* node, uint16_t propertyId, const void* value)
	{
		if (node)
			node->CallPropertySetter(propertyId, value);
	}

	static void SetPropFloat_86A6C0(Node* node, uint16_t propertyId, float value)
	{
		SetProp_86A6C0(node, propertyId, &value);
	}

	static void SetPropWord_86A6C0(Node* node, uint16_t propertyId, uint32_t value)
	{
		SetProp_86A6C0(node, propertyId, &value);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args);
	//  null guards are port-side (bird_root SendScript precedent).
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: SetVolModifierOnGroup (@0x485870 on tBuiltin):
	//  poll property on the given node (native: Cache params[0x398]
	//  node via @0x869E80), scale by factor, then set vol group.
	//  Buffer is {group, floatBits} as the builtin expects.
	static void VolGroup(Node* node, uint32_t propertyIndex, int group, float factor)
	{
		float value = 0.0f;
		PollFloat_869E80(node, propertyIndex, value);
		value *= factor;
		if (!tBuiltin)
			return;
		int buf[2] = {group, *(int*)&value};
		tBuiltin->SetVolModifierOnGroup(buf);
	}

	//  Purpose: the four-group vol block used by Helper_4B91D0 and
	//  several states: Cache params[0x398] node properties
	//  0xD/0xE/0xB/0xC to groups 0/1/2/3 (unscaled).
	static void VolGroupsCache398()
	{
		Node* volNode = ParamNode(CacheScriptNode, 0x398);
		VolGroup(volNode, 0xD, 0, 1.0f);
		VolGroup(volNode, 0xE, 1, 1.0f);
		VolGroup(volNode, 0xB, 2, 1.0f);
		VolGroup(volNode, 0xC, 3, 1.0f);
	}

	//  Purpose: list(entity) (GlobalScriptsArray[65]) ops in repo
	//  PerformOperation pointer-array conventions (op3 clear,
	//  op9 push_back, op5 size; master_mission_ctrl precedents).
	static void EntityListClear(uint32_t listWord)
	{
		if (!listWord)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return;
		uint32_t word = listWord;
		int* pp[1] = { (int*)&word };
		listType->PerformOperation(3, pp);
	}

	static void EntityListDeleteWord(uint32_t& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->Delete((char*)&word);
	}

	static void EntityListReturnNew(uint32_t& word)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->ReturnNew(&word);
	}

	//  Purpose: raw native list storage reads (camera_system
	//  Helper_4CE0B0 precedent): buffer = [[storage+4]+4],
	//  count = [storage+8] / elemSizeDwords, element word at
	//  buffer + elemSizeDwords*idx*4. Null/zero guards are
	//  port-side (native dereferences unchecked). Used where the
	//  native loops index the holder struct's list fields by
	//  raw offsets (params+0x1C / +0x20 holder structs, params
	//  +0x78 number list, Cache params+0x400 entity list).
	static char* RawListBuffer(const void* storage)
	{
		//  Port ListType storage is a std::vector<char>* (ReturnNew):
		//  the element buffer is vector data, not [[storage+4]+4].
		if (!storage || (uintptr_t)storage < 0x1000000)
			return nullptr;
		auto* list = (std::vector<char>*)storage;
		return list->data();
	}

	static int RawListCount(const void* storage, int elemSizeDwords)
	{
		if (!storage || (uintptr_t)storage < 0x1000000 || elemSizeDwords == 0)
			return 0;
		const auto* list = (const std::vector<char>*)storage;
		return (int)(list->size() / ((size_t)elemSizeDwords * 4));
	}

	static int ListElemSizeDwords(int globalIndex)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[globalIndex];
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	static uint32_t RawListElemWord(const void* storage, int index, int elemSizeDwords)
	{
		if (!storage || (uintptr_t)storage < 0x1000000 || elemSizeDwords == 0 || index < 0)
			return 0;
		auto* list = (std::vector<char>*)storage;
		const size_t stride = (size_t)elemSizeDwords * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}

	static float RawListElemFloat(const void* storage, int index, int elemSizeDwords)
	{
		uint32_t word = RawListElemWord(storage, index, elemSizeDwords);
		return *(const float*)&word;
	}

	static Node* RawListElemNode(const void* storage, int index, int elemSizeDwords)
	{
		return (Node*)(uintptr_t)RawListElemWord(storage, index, elemSizeDwords);
	}

	//  Purpose: model the s_genericres struct (GlobalScriptsArray
	//  [255], fields {pResource Entity, pPlaceholder Entity}) slot
	//  operations used throughout this script: ReturnNew
	//  (@0x87AE70) allocates a zeroed 2-word buffer into the slot,
	//  Delete (@0x87AE10) frees the buffer without nulling the
	//  slot (native), Clone (@0x87AD80) copies the 2 words.
	//  StructType implements those three overrides itself
	//  (StructType.h); this helper keeps the older raw-buffer form
	//  for code that stores the handle itself, following the
	//  master_mission_ctrl MissionDataNew/Delete precedent.
	static void GenericResDelete(uint32_t& slot)
	{
		uint32_t* buf = (uint32_t*)(uintptr_t)slot;
		delete[] buf;
	}

	static void GenericResReturnNew(uint32_t& slot)
	{
		slot = (uint32_t)(uintptr_t)new uint32_t[2]();
	}

	static void GenericResCloneWords(const uint32_t* srcWords, uint32_t& slot)
	{
		uint32_t* buf = (uint32_t*)(uintptr_t)slot;
		if (buf && srcWords)
		{
			buf[0] = srcWords[0];
			buf[1] = srcWords[1];
		}
	}

	//  Purpose: SoundSlot bitfield setters (@0x4B8F40 SetGroup,
	//  @0x4B8F60 Set3DEnabled, @0x4B8F90 SetIsSoloMode) on the
	//  sound-slot node held in a params slot (SoundSlot derives
	//  from Node; repo cast precedent Scene.cpp/SoundSlot.cpp).
	//  Null guard is port-side.
	static void SoundSlotSetGroup(Node* node, int group)
	{
		if (node)
			((SoundSlot*)node)->SetGroup(group);
	}

	static void SoundSlotSet3DEnabled(Node* node, bool enabled)
	{
		if (node)
			((SoundSlot*)node)->Set3DEnabled(enabled);
	}

	static void SoundSlotSetSoloMode(Node* node, bool enabled)
	{
		if (node)
			((SoundSlot*)node)->SetIsSoloMode(enabled);
	}

	//  Purpose: SetNoUpdatePos (@0x4B8FB0): native toggles bit 29
	//  (0x20000000) of the word at this+0x74. SoundEmitter.h is
	//  not complete in this TU, so the native bitfield body is
	//  reproduced directly on the emitter node word at +0x74
	//  (camera_gfx_ctrl raw-offset precedent).
	static void SoundEmitterSetNoUpdatePos(Node* node, bool noUpdate)
	{
		if (!node)
			return;
		uint32_t* flags = reinterpret_cast<uint32_t*>((char*)node + 0x74);
		const uint32_t mask = 0x20000000;
		if (noUpdate)
			*flags |= mask;
		else
			*flags &= ~mask;
	}

	//  Purpose: native @0x62E1B0 flag helper (cdecl (thread, pair)
	//  with pair={nodeWord, maskWord}): when pair[0] is non-null,
	//  node SetFlags((flags & ~mask) & 0xFFF) via @0x500BE0
	//  (Node::SetFlags thunk; bird_root Helper_62E140 sibling).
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

	//  Purpose: emitter routing block @0x4B9020 (GOG has the real
	//  body here; the old dump had the SecuROM thunk
	//  jmp *[0x12AF408]): poll 0x1F2 on params+0x54 -- live:
	//  TriggerGlobal 0x67 then TriggerScript (0x4A,0xE8) on it;
	//  else when Cache params[0x5B4] is set and params+0xD4 is
	//  clear: the same pair on params+0x58; else the same pair on
	//  params+0x50. Every trigger is followed by a thread+0x3C
	//  gate. The second argument is a by-value scratch word the
	//  native polls into (callers pass 0).
	static void VmCall_4B9020(ScriptThread* thread, int scratch)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		uint32_t probe = (uint32_t)scratch;

		PollWord_86A6A0(ParamNode(node, 0x54), 0x1F2, probe);
		if (probe != 0)
		{
			if (Node* emitter = ParamNode(node, 0x54))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasCallStackRef())
				return;
			if (Node* emitter = ParamNode(node, 0x54))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			return;
		}

		if (CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] != 0)
		{
			if (parameters[0xD4 / sizeof(uint32_t)] != 0)
				return;
			if (Node* emitter = ParamNode(node, 0x58))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasCallStackRef())
				return;
			if (Node* emitter = ParamNode(node, 0x58))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			return;
		}

		if (Node* emitter = ParamNode(node, 0x50))
			emitter->TriggerGlobalScript(0x67, nullptr);
		if (thread->HasCallStackRef())
			return;
		if (Node* emitter = ParamNode(node, 0x50))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
	}

	//  Purpose: emitter-liveness probe @0x4B90F0 (GOG real body;
	//  old dump: SecuROM thunk jmp *[0x12AF9B8]): counts the live
	//  0x1F2 polls on the current node's params
	//  0x50/0x54/0x58/0x5C/0x60/0x64 (for 0x5C a dead poll still
	//  counts when Cache params[0x5B0] is set) and stores the
	//  count in *out. Helper_4B9530/Helper_4B96B0 treat >= 5 as
	//  "all emitters live" and then run the @0x4B9020 block.
	static void VmCall_4B90F0(ScriptThread*, int* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int count = 0;
		uint32_t word = 0;

		PollWord_86A6A0(ParamNode(node, 0x50), 0x1F2, word);
		if (word != 0)
			++count;
		PollWord_86A6A0(ParamNode(node, 0x54), 0x1F2, word);
		if (word != 0)
			++count;
		PollWord_86A6A0(ParamNode(node, 0x58), 0x1F2, word);
		if (word != 0)
			++count;
		PollWord_86A6A0(ParamNode(node, 0x5C), 0x1F2, word);
		if (word != 0)
			++count;
		else if (CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)] != 0)
			++count;
		PollWord_86A6A0(ParamNode(node, 0x60), 0x1F2, word);
		if (word != 0)
			++count;
		PollWord_86A6A0(ParamNode(node, 0x64), 0x1F2, word);
		if (word != 0)
			++count;

		if (out)
			*out = count;
	}

	//  Purpose: script init helper @0x4B91D0 (cdecl (thread, 0);
	//  called by State_4B9EA0): journals _86B4B0(0x46), clears the
	//  list(entity) at params+0x12C (op3 on Global[65]), resolves
	//  StreamEmitter01..08 / MissionSoundEmitter(+2) child nodes
	//  into params+0x48..0x64/+0x70/+0x74 (journaled 0xD..0x14,
	//  0x17, 0x18; FindNode_Impl @88EB60, FindNode init pattern),
	//  applies the 0xD/0xE/0xB/0xC vol groups from the Cache
	//  params[0x398] node, then pushes params[0x7C] copies of
	//  0.0f onto the list(number) at params+0x78 (op9 on
	//  Global[18], journaled _86B4B0(0x19) per push). Gates on
	//  thread+0x3C between finds (native jumps to the epilogue).
	static void Helper_4B91D0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		auto findNode = [](Node* context, const char* name) -> Node*
		{
			if (!context)
				return nullptr;
			int args[2] = {0, (int)name};
			context->FindNode_Impl(args);
			return (Node*)(uintptr_t)(uint32_t)args[0];
		};
		auto storeFind = [&](const char* name, int byteOffset, int journalId) -> bool
		{
			Node* found = findNode(node, name);
			node->_86B4B0((uint32_t)journalId);
			parameters[byteOffset / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
			return thread->HasCallStackRef();
		};

		node->_86B4B0(0x46);
		EntityListClear(parameters[0x12C / sizeof(uint32_t)]);

		if (storeFind("StreamEmitter01", 0x48, 0xD))
			return;
		if (storeFind("StreamEmitter02", 0x4C, 0xE))
			return;
		if (storeFind("StreamEmitter03", 0x50, 0xF))
			return;
		if (storeFind("StreamEmitter04", 0x54, 0x10))
			return;
		if (storeFind("StreamEmitter05", 0x58, 0x11))
			return;
		if (storeFind("StreamEmitter06", 0x5C, 0x12))
			return;
		if (storeFind("StreamEmitter07", 0x60, 0x13))
			return;
		if (storeFind("StreamEmitter08", 0x64, 0x14))
			return;
		if (storeFind("MissionSoundEmitter", 0x70, 0x17))
			return;
		if (storeFind("MissionSoundEmitter2", 0x74, 0x18))
			return;

		VolGroupsCache398();

		DataType* const numberListType = (DataType*)GlobalScriptsArray[18];
		int pushed = 0;
		while (pushed < (int)parameters[0x7C / sizeof(uint32_t)])
		{
			node->_86B4B0(0x19);
			if (numberListType)
			{
				uint32_t listWord = parameters[0x78 / sizeof(uint32_t)];
				const float zero = 0.0f;
				int* pp[2] = { (int*)(uintptr_t)*(const uint32_t*)&zero, (int*)&listWord };
				numberListType->PerformOperation(9, pp);
			}
			++pushed;
		}
	}

	//  Purpose: shared body of twins Helper_4B9530 (emitter A:
	//  params+0x60/+0x34, send word 8) and Helper_4B96B0
	//  (emitter B: params+0x64/+0x38, send word 9), byte-identical
	//  apart from those offsets/word: bail when params+0x124 or
	//  the slot node word is zero; probe VmCall_4B90F0, and for
	//  out >= 5 run VmCall_4B9020 (both helpers above) gated on
	//  thread+0x3C; poll emitter property 0x1F2 -- nonzero:
	//  TriggerGlobal 0x67 then SendScript -4 (buf {node, word,
	//  0.1f}) to the Cache params[0x254] params[0x50] node and
	//  return; zero: TriggerScript (0x4A,0xE8), setter
	//  0xE2=1, TriggerScript (0x4D,0xDE,{node,0}) on the slot
	//  node, AddScriptProperty 4=1, TriggerScript
	//  (0x49,0xE7,{slotNode, Cache params[0x240]}) on emitter.
	static void HelperEmit_4B9530(ScriptThread* thread, int emitterOffset, int slotOffset, int sendWord)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x124 / sizeof(uint32_t)] != 0)
			return;
		if (parameters[slotOffset / sizeof(uint32_t)] == 0)
			return;

		int probeOut = 0;
		VmCall_4B90F0(thread, &probeOut);
		if (probeOut >= 5)
		{
			ScriptThread::CurrentScriptNode = node;
			VmCall_4B9020(thread, 0);
			if (thread->HasCallStackRef())
				return;
		}

		Node* emitter = ParamNode(node, emitterOffset);
		uint32_t pollWord = 0;
		PollWord_86A6A0(emitter, 0x1F2, pollWord);
		if (pollWord != 0)
		{
			if (emitter)
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasCallStackRef())
				return;
			Node* chain = ParamNode(CacheScriptNode, 0x254);
			Node* target = ParamNode(chain, 0x50);
			uint32_t buf[3] = {(uint32_t)(uintptr_t)node, (uint32_t)sendWord,
			                   *(const uint32_t*)(const float[]){0.1f}};
			SendScript_869E60(target, -4, buf);
			return;
		}

		if (emitter)
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		if (thread->HasCallStackRef())
			return;
		SetPropWord_86A6C0(emitter, 0xE2, 1);
		Node* slotNode = ParamNode(node, slotOffset);
		uint32_t bufDE[2] = {(uint32_t)(uintptr_t)node, 0};
		if (slotNode)
			slotNode->TriggerScript(0x4D, 0xDE, (const uint8_t*)bufDE);
		if (thread->HasCallStackRef())
			return;
		{
			uint32_t one = 1;
			if (emitter)
				emitter->AddScriptProperty(4, &one);
		}
		uint32_t bufE7[2] = {(uint32_t)(uintptr_t)slotNode,
		                    CacheScriptNode->m_Parameters[0x240 / sizeof(uint32_t)]};
		if (emitter)
			emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)bufE7);
	}

	//  Purpose: emitter-A activation helper @0x4B9530 (see
	//  HelperEmit_4B9530): emitter params+0x60, slot params+0x34,
	//  send word 8.
	static void Helper_4B9530(ScriptThread* thread, int)
	{
		HelperEmit_4B9530(thread, 0x60, 0x34, 8);
	}

	//  Purpose: emitter-B activation helper @0x4B96B0 (see
	//  HelperEmit_4B9530): emitter params+0x64, slot params+0x38,
	//  send word 9.
	static void Helper_4B96B0(ScriptThread* thread, int)
	{
		HelperEmit_4B9530(thread, 0x64, 0x38, 9);
	}

	//  Purpose: sound-slot routing helper @0x4B9830 (cdecl
	//  (thread, 0); called by Handler_4BA960 final state): with
	//  srcNode = params+0x24, caches the 0x1E2 pitch/volume of
	//  the active emitter (mode params+0xB4: 1 -> +0x64, 2 ->
	//  +0x60), computes clamped fade ratios local3C/local40 from
	//  params+0x28/+0x2C/+0x30/+0x84 (50.0f when +0x2C <= 0);
	//  mode-1/mode-2 direct paths journal 0x20/0x21 or
	//  0x1E/0x1F and set params+0x8C..0x98 (×5000 slope when
	//  +0x2C == 0, else /+0x2C ×0.04) then return; otherwise the
	//  mode 1/2 bodies write both emitter pairs, copy property
	//  0x1E6, TriggerGlobal 0x67, journal 0x9/0x8, store the slot
	//  node (+0x34/+0x38), set 3D off / E2=1 / 1E8=1 / group 1
	//  and run Helper_4B9530/96B0; counter params+0xB4 cycles
	//  1->2->3->1 (journaled 0x28). Returns when params+0x24
	//  is zero.
	static void Helper_4B9830(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		if (parameters[0x24 / sizeof(uint32_t)] == 0)
			return;

		bool routed = false;
		float prevValue = 0.0f;
		if ((int)parameters[0xB4 / sizeof(uint32_t)] == 1)
		{
			PollFloat_86A6A0(ParamNode(node, 0x64), 0x1E2, prevValue);
		}
		else if ((int)parameters[0xB4 / sizeof(uint32_t)] == 2)
		{
			PollFloat_86A6A0(ParamNode(node, 0x60), 0x1E2, prevValue);
		}

		Node* srcNode = ParamNode(node, 0x24);
		const float p30 = paramF(0x30);
		float p2C = paramF(0x2C);
		float local38 = paramF(0x28);
		if (local38 < 0.0f)
			PollFloat_86A6A0(srcNode, 0x1E2, local38);
		if (paramF(0x84) <= local38)
		{
			//  keep local38 (native jbe skip)
		}
		else
		{
			local38 = paramF(0x84);
		}

		float local3C, local40;
		if (0.0f < p2C)
		{
			local3C = (local38 - paramF(0x84)) / p2C;
			if (!(local3C > 0.0f))
				local3C = 0.0f;
			local40 = (paramF(0x84) - prevValue) / p30;
			if (!(local40 > 0.0f))
				local40 = 0.0f;
		}
		else
		{
			local3C = 50.0f;
			local40 = 50.0f;
		}

		Node* emitter64 = ParamNode(node, 0x64);
		uint32_t routedNode = 0;
		PollWord_86A6A0(emitter64, 0x1F2, routedNode);
		if ((int)parameters[0xB4 / sizeof(uint32_t)] == 1 &&
		    parameters[0x24 / sizeof(uint32_t)] == parameters[0x38 / sizeof(uint32_t)] &&
		    routedNode != 0)
		{
			node->_86B4B0(0x20);
			paramF(0x94) = local38;
			routed = true;
			float pitch = 0.0f;
			PollFloat_86A6A0(emitter64, 0x1E2, pitch);
			node->_86B4B0(0x21);
			if (p2C == 0.0f)
				paramF(0x98) = (local38 - pitch) * 5000.0f;
			else
				paramF(0x98) = ((local38 - pitch) / p2C) * 0.04f;
			return;
		}

		Node* emitter60 = ParamNode(node, 0x60);
		PollWord_86A6A0(emitter60, 0x1F2, routedNode);
		if ((int)parameters[0xB4 / sizeof(uint32_t)] == 2 &&
		    parameters[0x24 / sizeof(uint32_t)] == parameters[0x34 / sizeof(uint32_t)] &&
		    routedNode != 0)
		{
			node->_86B4B0(0x1E);
			paramF(0x8C) = local38;
			routed = true;
			float pitch = 0.0f;
			PollFloat_86A6A0(emitter60, 0x1E2, pitch);
			node->_86B4B0(0x1F);
			if (p2C == 0.0f)
				paramF(0x90) = (local38 - pitch) * 5000.0f;
			else
				paramF(0x90) = ((local38 - pitch) / p2C) * 0.04f;
			return;
		}

		if (routed)
			return;

		const int mode = (int)parameters[0xB4 / sizeof(uint32_t)];
		if (mode == 1)
		{
			node->_86B4B0(0x20);
			paramF(0x94) = paramF(0x84);
			node->_86B4B0(0x21);
			paramF(0x98) = local40 * 0.04f;
			node->_86B4B0(0x1E);
			paramF(0x8C) = local38;
			node->_86B4B0(0x1F);
			paramF(0x90) = local3C * 0.04f;
			SetPropFloat_86A6C0(emitter60, 0x1E2, paramF(0x84));
			float copied = 0.0f;
			PollFloat_86A6A0(srcNode, 0x1E6, copied);
			SetPropFloat_86A6C0(emitter60, 0x1E6, copied);
			//  NOTE: native copies property 0x1E6 as a word
			//  through the same stack slot; float view here.
			if (emitter60)
				emitter60->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(8);
			parameters[0x34 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)srcNode;
			SoundSlotSet3DEnabled(srcNode, false);
			SetPropWord_86A6C0(srcNode, 0xE2, 1);
			SoundSlotSetGroup(srcNode, 1);
			SetPropWord_86A6C0(emitter60, 0xE2, 1);
			SetPropWord_86A6C0(emitter60, 0x1E8, 1);
			ScriptThread::CurrentScriptNode = node;
			Helper_4B9530(thread, 0);
			if (thread->HasCallStackRef())
				return;
		}
		else if (mode == 2)
		{
			node->_86B4B0(0x1E);
			paramF(0x8C) = paramF(0x84);
			node->_86B4B0(0x1F);
			paramF(0x90) = local40 * 0.04f;
			node->_86B4B0(0x20);
			paramF(0x94) = local38;
			node->_86B4B0(0x21);
			paramF(0x98) = local3C * 0.04f;
			SetPropFloat_86A6C0(emitter64, 0x1E2, paramF(0x84));
			float copied = 0.0f;
			PollFloat_86A6A0(srcNode, 0x1E6, copied);
			SetPropFloat_86A6C0(emitter64, 0x1E6, copied);
			if (emitter64)
				emitter64->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasCallStackRef())
				return;
			node->_86B4B0(9);
			parameters[0x38 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)srcNode;
			SoundSlotSet3DEnabled(srcNode, false);
			SetPropWord_86A6C0(srcNode, 0xE2, 1);
			SetPropWord_86A6C0(emitter64, 0xE2, 1);
			SetPropWord_86A6C0(emitter64, 0x1E8, 1);
			SoundSlotSet3DEnabled(srcNode, false);
			SoundSlotSetGroup(srcNode, 1);
			ScriptThread::CurrentScriptNode = node;
			Helper_4B96B0(thread, 0);
			if (thread->HasCallStackRef())
				return;
		}

		node->_86B4B0(0x28);
		parameters[0xB4 / sizeof(uint32_t)] += 1;
		if ((int)parameters[0xB4 / sizeof(uint32_t)] > 2)
		{
			node->_86B4B0(0x28);
			parameters[0xB4 / sizeof(uint32_t)] = 1;
		}
	}

	//  Purpose: vol/mode refresh helper @0x4C38D5 (cdecl
	//  (thread, 0) via the @0x4C38D0 -> @0x434296 SecuROM thunk
	//  chain; callers preset CurrentScriptNode): when Cache
	//  params[0x5B4] > 0, zero properties 0x1E2 on params
	//  +0x48/+0x4C/+0x50; apply vol groups D/E/B/C (×0.4 when
	//  params+0xD0+params+0xD4 > 0, else unscaled) from the
	//  Cache params[0x398] node; then by Cache params[0x5B4]
	//  mode 1/2/3 copy property 0x1E2 from Cache params[0x400]
	//  list elements [0]/[1]/[2] to params+0x50/+0x4C/+0x48
	//  (journaled Cache _86B4B0(0xE0) before each read).
	static void Helper_4C38D5(ScriptThread*, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		uint32_t* cacheParams = CacheScriptNode->m_Parameters;
		if ((int)cacheParams[0x5B4 / sizeof(uint32_t)] > 0)
		{
			SetPropFloat_86A6C0(ParamNode(node, 0x48), 0x1E2, 0.0f);
			SetPropFloat_86A6C0(ParamNode(node, 0x4C), 0x1E2, 0.0f);
			SetPropFloat_86A6C0(ParamNode(node, 0x50), 0x1E2, 0.0f);
		}

		const int scaled = (int)parameters[0xD4 / sizeof(uint32_t)] +
		                   (int)parameters[0xD0 / sizeof(uint32_t)];
		Node* volNode = ParamNode(CacheScriptNode, 0x398);
		const float factor = (scaled > 0) ? 0.4f : 1.0f;
		VolGroup(volNode, 0xD, 0, factor);
		VolGroup(volNode, 0xE, 1, factor);
		VolGroup(volNode, 0xB, 2, factor);
		VolGroup(volNode, 0xC, 3, 1.0f);

		const int mode = (int)cacheParams[0x5B4 / sizeof(uint32_t)];
		const int elemSize = ListElemSizeDwords(65);
		const void* list400 = (const void*)(uintptr_t)cacheParams[0x400 / sizeof(uint32_t)];
		if (mode < 1 || mode > 3)
			return;
		CacheScriptNode->_86B4B0(0xE0);
		Node* elem = RawListElemNode(list400, 0, elemSize);
		//  index checks below use the already-journalled list;
		//  element index is mode-1 ([0]/[1]/[2]).
		elem = RawListElemNode(list400, mode - 1, elemSize);
		if (!elem)
			return;
		CacheScriptNode->_86B4B0(0xE0);
		elem = RawListElemNode(list400, mode - 1, elemSize);
		float value = 0.0f;
		PollFloat_86A6A0(elem, 0x1E2, value);
		const int targetOffset = (mode == 1) ? 0x50 : (mode == 2) ? 0x4C : 0x48;
		SetPropFloat_86A6C0(ParamNode(node, targetOffset), 0x1E2, value);
		(void)paramF;
	}

	//  Purpose: max-of-list helper @0x4C3C90 (cdecl (thread,
	//  float* out); called by Handler_4C5900): when
	//  params+0x80 (count) is zero, *out = 1.0f; else scanning
	//  the number list at params+0x78 (Global[18] element size,
	//  raw buffer [[W+4]+4] reads, journaled _86B4B0(0x19)
	//  throughout) for the maximum element, then subtracting
	//  that max from every element via PerformOperation op11
	//  (assign) in a second journaled pass; *out = max.
	static void Helper_4C3C90(ScriptThread*, float* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int count = (int)parameters[0x80 / sizeof(uint32_t)];
		if (count == 0)
		{
			if (out)
				*out = 1.0f;
			return;
		}

		DataType* const numberListType = (DataType*)GlobalScriptsArray[18];
		const int elemSize = ListElemSizeDwords(18);
		const void* storage = (const void*)(uintptr_t)parameters[0x78 / sizeof(uint32_t)];

		node->_86B4B0(0x19);
		float maximum = RawListElemFloat(storage, 0, elemSize);
		for (int i = 1; i < count; ++i)
		{
			node->_86B4B0(0x19);
			const float value = RawListElemFloat(storage, i, elemSize);
			if (!(maximum <= value))
				continue;
			node->_86B4B0(0x19);
			maximum = value;
		}

		for (int i = 0; i < count; ++i)
		{
			node->_86B4B0(0x19);
			node->_86B4B0(0x19);
			const float value = RawListElemFloat(storage, i, elemSize) - maximum;
			if (numberListType)
			{
				uint32_t listWord = parameters[0x78 / sizeof(uint32_t)];
				int idx = i;
				float val = value;
				int* pp[3] = { &idx, (int*)&val, (int*)&listWord };
				numberListType->PerformOperation(11, pp);
			}
		}

		if (out)
			*out = maximum;
	}

	//  Purpose: emitter takeover helper @0x4C3DD0 (cdecl
	//  (thread, int* index); called by Helper_4C4120/
	//  Helper_4C56C0): bail when params+0x124/+0xBC set or both
	//  emitter candidates (params+0x50 then +0x54 by polling
	//  0x1F2) are live; journal (2), read entity element
	//  [index] from the params+0x1C holder lists (entity list
	//  via *W, number list via W+4) and float element (poll
	//  0x1E2 from it when negative, else the stored float);
	//  copy 0x1E2/0x1E6 to the chosen emitter, TriggerGlobal
	//  0x67 + TriggerScript (0x4A,0xE8), setters 0x1E8=0 and
	//  0xE2 copy, SetParent(node); journal (2), second-list
	//  element -> SetWorldPos (or Set3DEnabled(0)), copy
	//  0x1DD/0x1DC/0x1DE, Set3DEnabled/SetGroup on the source
	//  node, TriggerScript (0x4A,0xE8)/(0x4D,0xDE,{0,0}),
	//  AddScriptProperty 4=1, TriggerScript (0x49,0xE7,
	//  {srcNode, Cache params[0x220]}). Gates on thread+0x3C.
	static void Helper_4C3DD0(ScriptThread* thread, int* indexPtr)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x124 / sizeof(uint32_t)] != 0)
			return;
		if (parameters[0xBC / sizeof(uint32_t)] != 0)
			return;

		Node* emitter = ParamNode(node, 0x50);
		uint32_t pollWord = 0;
		PollWord_86A6A0(emitter, 0x1F2, pollWord);
		if (pollWord != 0)
			emitter = ParamNode(node, 0x54);
		PollWord_86A6A0(emitter, 0x1F2, pollWord);
		if (pollWord != 0)
			return;

		const int index = indexPtr ? *indexPtr : 0;
		const int elem65 = ListElemSizeDwords(65);
		const int elem18 = ListElemSizeDwords(18);
		uint32_t holderWord = parameters[0x1C / sizeof(uint32_t)];
		const void* holderStruct = (const void*)(uintptr_t)holderWord;
		const void* entityStorage = holderStruct
			? (const void*)(uintptr_t)*(const uint32_t*)holderStruct : nullptr;
		const void* numberStorage = holderStruct
			? (const void*)(uintptr_t)*(const uint32_t*)((const char*)holderStruct + 4) : nullptr;
		const void* entity2Storage = holderStruct
			? (const void*)(uintptr_t)*(const uint32_t*)((const char*)holderStruct + 0x14) : nullptr;

		node->_86B4B0(2);
		Node* srcNode = RawListElemNode(entityStorage, index, elem65);
		node->_86B4B0(2);

		float value = RawListElemFloat(numberStorage, index, elem18);
		if (value < 0.0f)
		{
			PollFloat_86A6A0(srcNode, 0x1E2, value);
		}
		else
		{
			node->_86B4B0(2);
			value = RawListElemFloat(numberStorage, index, elem18);
		}
		SetPropFloat_86A6C0(emitter, 0x1E2, value);

		float copied = 0.0f;
		PollFloat_86A6A0(srcNode, 0x1E6, copied);
		SetPropFloat_86A6C0(emitter, 0x1E6, copied);
		if (emitter)
			emitter->TriggerGlobalScript(0x67, nullptr);
		if (thread->HasCallStackRef())
			return;
		if (emitter)
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		if (thread->HasCallStackRef())
			return;
		SetPropWord_86A6C0(emitter, 0x1E8, 0);
		uint32_t propWord = 0;
		PollWord_86A6A0(srcNode, 0xE2, propWord);
		SetProp_86A6C0(emitter, 0xE2, &propWord);
		if (emitter)
			emitter->SetParent(node);
		node->_86B4B0(2);

		Node* worldNode = RawListElemNode(entity2Storage, index, elem65);
		bool worldSet = false;
		if (worldNode)
		{
			Vector4f worldPos;
			worldNode->GetWorldPos(worldPos);
			int posBuf[4] = {*(const int*)&((const float*)&worldPos)[0],
			                 *(const int*)&((const float*)&worldPos)[1],
			                 *(const int*)&((const float*)&worldPos)[2], 0};
			if (emitter)
				emitter->SetWorldPos(posBuf);
			worldSet = true;
		}
		if (thread->HasCallStackRef())
			return;

		float prop = 0.0f;
		PollFloat_86A6A0(srcNode, 0x1DD, prop);
		SetPropFloat_86A6C0(emitter, 0x1DD, prop);
		PollFloat_86A6A0(srcNode, 0x1DC, prop);
		SetPropFloat_86A6C0(emitter, 0x1DC, prop);
		PollFloat_86A6A0(srcNode, 0x1DE, prop);
		SetPropFloat_86A6C0(emitter, 0x1DE, prop);

		if (worldSet)
			SoundSlotSet3DEnabled(srcNode, true);
		else
			SoundSlotSet3DEnabled(srcNode, false);
		SoundSlotSetGroup(srcNode, 1);
		if (emitter)
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		if (thread->HasCallStackRef())
			return;
		{
			uint32_t buf[2] = {0, 0};
			if (srcNode)
				srcNode->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		if (thread->HasCallStackRef())
			return;
		{
			uint32_t one = 1;
			if (emitter)
				emitter->AddScriptProperty(4, &one);
		}
		uint32_t bufE7[2] = {(uint32_t)(uintptr_t)srcNode,
		                    CacheScriptNode->m_Parameters[0x220 / sizeof(uint32_t)]};
		if (emitter)
			emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)bufE7);
	}

	//  Purpose: list randomize/sweep helper @0x4C4120 (cdecl
	//  (thread, 0); called by State_4C6830): journal (2)/(0x1B),
	//  count = params+0x1C holder's +0xC number list size into
	//  params+0x80; per element journal (0x19), Rand_number,
	//  journal (2)x3, value = (B[i]-A[i])*rand + A[i] over the
	//  +0xC/+0x8 sublists, op11-assign into params+0x78 list.
	//  Then journal (2) and sweep the +0x1C entity list:
	//  elements with property 0xE2 == 1 run Helper_4C3DD0 and
	//  get their number reset to 100000.0f (journaled 0x19).
	static void Helper_4C4120(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		DataType* const numberListType = (DataType*)GlobalScriptsArray[18];
		const int elem18 = ListElemSizeDwords(18);
		const int elem65 = ListElemSizeDwords(65);

		node->_86B4B0(2);
		node->_86B4B0(0x1B);

		uint32_t holderWord = parameters[0x1C / sizeof(uint32_t)];
		const void* holderStruct = (const void*)(uintptr_t)holderWord;
		const void* sub8Storage = holderStruct
			? (const void*)(uintptr_t)*(const uint32_t*)((const char*)holderStruct + 8) : nullptr;
		const void* subCStorage = holderStruct
			? (const void*)(uintptr_t)*(const uint32_t*)((const char*)holderStruct + 0xC) : nullptr;

		const int count = RawListCount(subCStorage, elem18);
		parameters[0x80 / sizeof(uint32_t)] = (uint32_t)count;

		for (int i = 0; i < count; ++i)
		{
			node->_86B4B0(0x19);
			float randomValue = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randomValue);
			node->_86B4B0(2);
			node->_86B4B0(2);
			node->_86B4B0(2);
			const float valueA = RawListElemFloat(sub8Storage, i, elem18);
			const float valueB = RawListElemFloat(subCStorage, i, elem18);
			const float mixed = (valueB - valueA) * randomValue + valueA;
			if (numberListType)
			{
				uint32_t listWord = parameters[0x78 / sizeof(uint32_t)];
				int idx = i;
				float val = mixed;
				int* pp[3] = { &idx, (int*)&val, (int*)&listWord };
				numberListType->PerformOperation(11, pp);
			}
		}

		node->_86B4B0(2);
		const void* entityStorage = holderStruct
			? (const void*)(uintptr_t)*(const uint32_t*)holderStruct : nullptr;
		const int entityCount = RawListCount(entityStorage, elem65);
		for (int i = 0; i < entityCount; ++i)
		{
			ScriptThread::CurrentScriptNode = node;
			node->_86B4B0(2);
			Node* elem = RawListElemNode(entityStorage, i, elem65);
			uint32_t propWord = 0;
			PollWord_86A6A0(elem, 0xE2, propWord);
			if (propWord == 1)
			{
				int idx = i;
				Helper_4C3DD0(thread, &idx);
				if (thread->HasCallStackRef())
					return;
				node->_86B4B0(0x19);
				if (numberListType)
				{
					uint32_t listWord = parameters[0x78 / sizeof(uint32_t)];
					float val = 100000.0f;
					int* pp[3] = { &idx, (int*)&val, (int*)&listWord };
					numberListType->PerformOperation(11, pp);
				}
			}
			node->_86B4B0(2);
		}
	}

	//  Purpose: per-frame number sweep @0x4C56C0 (cdecl (thread,
	//  0); called by Handler_4C5900): for i < params+0x80,
	//  journal (0x19); skip when params+0x78 number list
	//  element i >= 0.01f; journal (2), run Helper_4C3DD0 on
	//  entity element i when its 0xE2 property is zero (gated);
	//  journal (0x19), Rand_number, journal (2)x3, then
	//  op11-assign mixed (B[i]-A[i])*rand+A[i] into the
	//  params+0x78 list (A/B = params+0x1C +0x8/+0xC sublists).
	static void Helper_4C56C0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		DataType* const numberListType = (DataType*)GlobalScriptsArray[18];
		const int elem18 = ListElemSizeDwords(18);
		const int elem65 = ListElemSizeDwords(65);

		uint32_t holderWord = parameters[0x1C / sizeof(uint32_t)];
		const void* holderStruct = (const void*)(uintptr_t)holderWord;
		const void* sub8Storage = holderStruct
			? (const void*)(uintptr_t)*(const uint32_t*)((const char*)holderStruct + 8) : nullptr;
		const void* subCStorage = holderStruct
			? (const void*)(uintptr_t)*(const uint32_t*)((const char*)holderStruct + 0xC) : nullptr;
		const void* entityStorage = holderStruct
			? (const void*)(uintptr_t)*(const uint32_t*)holderStruct : nullptr;
		const void* numberStorage = (const void*)(uintptr_t)parameters[0x78 / sizeof(uint32_t)];

		for (int i = 0; i < (int)parameters[0x80 / sizeof(uint32_t)]; ++i)
		{
			node->_86B4B0(0x19);
			const float current = RawListElemFloat(numberStorage, i, elem18);
			if (0.01f <= current)
				continue;

			node->_86B4B0(2);
			Node* elem = RawListElemNode(entityStorage, i, elem65);
			uint32_t propWord = 0;
			PollWord_86A6A0(elem, 0xE2, propWord);
			if (propWord == 0)
			{
				int idx = i;
				ScriptThread::CurrentScriptNode = node;
				Helper_4C3DD0(thread, &idx);
				if (thread->HasCallStackRef())
					return;
			}

			node->_86B4B0(0x19);
			float randomValue = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randomValue);
			node->_86B4B0(2);
			node->_86B4B0(2);
			node->_86B4B0(2);

			const float valueA = RawListElemFloat(sub8Storage, i, elem18);
			const float valueB = RawListElemFloat(subCStorage, i, elem18);
			const float mixed = (valueB - valueA) * randomValue + valueA;
			if (numberListType)
			{
				uint32_t listWord = parameters[0x78 / sizeof(uint32_t)];
				int idx = i;
				float val = mixed;
				int* pp[3] = { &idx, (int*)&val, (int*)&listWord };
				numberListType->PerformOperation(11, pp);
			}
		}
	}

	//  Purpose: dispatcher thread handler @0x4B8FD0 (field_60
	//  partner via State_4B9EA0, thread handler for method
	//  0x11E): state 0 sets state=1 and SetSleepTime(-1.0f,
	//  false) (@48F2E0); states 1/2 gate pop(2) (-1 pops the
	//  callstack, 1 returns, other/no-ref pops); default pops.
	//  No AdjustStackSize / stack-size decrement (objdump).
	static void Handler_4B8FD0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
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
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: park thread handler @0x4B9E20 (field_60; thread
	//  handler for methods 0x13A/0x13B/0x13C/0x1C4/0x4A2):
	//  state 0 AdjustStackSize(1) (@48E6A0); states 1/2 gate
	//  pop(2) (-1: StackSize -= 1 then pop callstack, 1 returns,
	//  other falls to park); default StackSize -= 1 + pop.
	//  Park epilogue: state=1, Sleeping set / SleepRealTime
	//  cleared, GetSceneTime, sleep deadline -1.
	static void Handler_4B9E20(ScriptThread* thread)
	{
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

	//  Purpose: fade driver local @0x4BA5F0 (registered local
	//  (tTRUTH/tNUMBERs); transition handler stored by
	//  Handler_4BA960): AdjustStackSize(4) on state 0 (slot0=0);
	//  states 3/4 subtract RealTimePassed from slot3 (float) and
	//  frame-wait at state=3 while positive; the body polls
	//  0x1E2 on params+0x60/+0x64, adds params+0x90/+0x98 into
	//  slots 1/2, writes them back, clamps slot1/slot2 at
	//  params+0x8C/+0x94 (journaled 0x1F/0x21, zeroing the rates
	//  and TriggerGlobal 0x67 on reaching params+0x84, gated
	//  pop(1)/pop(2)), final setters, slot0=1 when both rates
	//  are zero; states 1/2 enter at pop(1)/pop(2) gates.
	//  Default: StackSize -= 4 + pop.
	static void Local_4BA5F0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&slots[index]);
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&parameters[byteOffset / sizeof(uint32_t)]);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(4);
			slots = &thread->CurrentLocalSlot(0);
			slots[0] = 0;
			goto BODY;

		case 1:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(1);
				if (result == -1)
					goto CLEANUP;
				if (result == 1)
					return;
			}
			goto FADE_Y;

		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == -1)
					goto CLEANUP;
				if (result == 1)
					return;
			}
			goto TAIL;

		case 3:
		case 4:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(4);
				if (result == -1)
					goto CLEANUP;
				if (result == 1)
					return;
			}
			slotF(3) = slotF(3) - Scene::RealTimePassed;
			if (slotF(3) > 0.0f)
				goto EPILOGUE;
			break;

		default:
			goto CLEANUP;
		}

	BODY:
		if (slots[0] != 0)
			goto CLEANUP;
		{
			float polled = 0.0f;
			PollFloat_86A6A0(ParamNode(node, 0x60), 0x1E2, polled);
			slotF(1) = polled + paramF(0x90);
			PollFloat_86A6A0(ParamNode(node, 0x64), 0x1E2, polled);
			slotF(2) = paramF(0x98) + polled;
			PollFloat_86A6A0(ParamNode(node, 0x60), 0x1E2, polled);
			SetPropFloat_86A6C0(ParamNode(node, 0x60), 0x1E2, polled + paramF(0x90));
			PollFloat_86A6A0(ParamNode(node, 0x64), 0x1E2, polled);
			SetPropFloat_86A6C0(ParamNode(node, 0x64), 0x1E2, paramF(0x98) + polled);
		}

		//  Fade X toward params+0x8C (native comiss pattern:
		//  rate > 0 needs slot1 >= target, rate < 0 needs
		//  slot1 <= target).
		if ((paramF(0x90) > 0.0f && slotF(1) >= paramF(0x8C)) ||
		    (paramF(0x90) < 0.0f && slotF(1) <= paramF(0x8C)))
		{
			slotF(1) = paramF(0x8C);
			node->_86B4B0(0x1F);
			paramF(0x90) = 0.0f;
			if (paramF(0x8C) == paramF(0x84))
			{
				if (Node* emitter = ParamNode(node, 0x60))
					emitter->TriggerGlobalScript(0x67, nullptr);
				slots = &thread->CurrentLocalSlot(0);
				if (thread->HasCallStackRef())
				{
					const int result = thread->PopFromStackAndSetCurrent(1);
					if (result == -1)
						goto CLEANUP;
					if (result == 1)
						return;
				}
			}
		}

	FADE_Y:
		if ((paramF(0x98) > 0.0f && slotF(2) >= paramF(0x94)) ||
		    (paramF(0x98) < 0.0f && slotF(2) <= paramF(0x94)))
		{
			slotF(2) = paramF(0x94);
			node->_86B4B0(0x21);
			paramF(0x98) = 0.0f;
			if (paramF(0x94) == paramF(0x84))
			{
				if (Node* emitter = ParamNode(node, 0x64))
					emitter->TriggerGlobalScript(0x67, nullptr);
				slots = &thread->CurrentLocalSlot(0);
				if (thread->HasCallStackRef())
				{
					const int result = thread->PopFromStackAndSetCurrent(2);
					if (result == -1)
						goto CLEANUP;
					if (result == 1)
						return;
				}
			}
		}

	TAIL:
		SetPropFloat_86A6C0(ParamNode(node, 0x60), 0x1E2, slotF(1));
		SetPropFloat_86A6C0(ParamNode(node, 0x64), 0x1E2, slotF(2));
		if (paramF(0x90) == 0.0f && paramF(0x98) == 0.0f)
			slots[0] = 1;

	EPILOGUE:
		//  Native compares the constant 0.04f ([0x9BE218])
		//  against 0 here (always above) and frame-waits.
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	CLEANUP:
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: dispatcher local @0x4C5820 (registered null
	//  local; transition handler stored by State_4C60F0):
	//  state 0 journals _86B4B0(0x42), params+0x11C = 0,
	//  state=1 and PushToCallStack Handler_4C42F0 (argNumber 0,
	//  dummy = GlobalScriptsArray[55] @[0xA3B880]); states 1/2
	//  gate pop(2) then TriggerGlobal 0x2A7 (args = Cache
	//  params[0x5AC] word) on the node when that word is
	//  non-null; state 3 / fallthrough gate pop(3); default
	//  and exits pop the callstack.
	static void Local_4C5820(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			node->_86B4B0(0x42);
			parameters[0x11C / sizeof(uint32_t)] = 0;
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_4C42F0, 0, node,
			                        (void*)GlobalScriptsArray[55]);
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
			{
				Node* target = ParamNode(CacheScriptNode, 0x5AC);
				if (!target)
				{
					thread->PopFromCallstack();
					return;
				}
				uint32_t buf[1] = {CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)]};
				node->TriggerGlobalScript(0x2A7, buf);
			}
			break;

		case 3:
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		if (thread->HasCallStackRef())
		{
			const int result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
			{
				thread->PopFromCallstack();
				return;
			}
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: 27-state sound routing thread handler @0x4BA960
	//  (thread handler for method 0x384; jump table
	//  @0x4BB84C): AdjustStackSize(15) on state 0 allocates the
	//  slot frame (0 flag, 1/2 list indices, 3 loop index, 4
	//  temp flag, 5/6/7 flags, 8..11 fade floats, 12 timer,
	//  13 node temp, 14 float). State 0 scans the holder list
	//  at params+0x20 ([*W] entity storage, raw reads) for the
	//  first elements routed to emitters params+0x50/+0x54
	//  (slot1/slot2), derives slot6/slot7/slot5 availability
	//  flags, seeds fade pairs (slots 8..11) and timer 1.0,
	//  then flows through gated pop(2)..pop(26) blocks:
	//  TriggerGlobal 0x67 / TriggerScript (0x4A,0xE8) on
	//  emitters, slot-node playback setup (Set3D/SetGroup/
	//  0xE2/TriggerScript 0x4D,0xDE, property copies
	//  0x1E6/0x1DD/0x1DC, number-list float setter, SetParent,
	//  world-pos copy or zero-pos fallback, AddScriptProperty
	//  4=1, TriggerGlobal 0xE6 with Cache params[0x220]), the
	//  mirrored B-emitter setup, fade-out timers (states
	//  21/23 writing 0x1E2 = slot14*timer), and the final
	//  params+0x68/+0x6C routed flags + Helper_4B9830 +
	//  StoreMethodInformation(-1) pairing Handler_4BA960 ->
	//  Local_4BA5F0. Timer states frame-wait at states
	//  1/0x15/0x17; -1 gates and default run the cleanup
	//  (StackSize -= 15, pop callstack). [0x9BBEC8] is the
	//  timer rate constant 5.0f ([0x9BBEC8] per camera_system
	//  Handler_4CD360, verified in image).
	static void Handler_4BA960(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&slots[index]);
		};
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto holderStorage = [&](int fieldOffset) -> const void*
		{
			uint32_t word = parameters[0x20 / sizeof(uint32_t)];
			if (!word)
				return nullptr;
			if (fieldOffset == 0)
				return (const void*)(uintptr_t)*(const uint32_t*)(uintptr_t)word;
			return (const void*)(uintptr_t)*(const uint32_t*)((const char*)(uintptr_t)word + fieldOffset);
		};
		const int elem65 = ListElemSizeDwords(65);
		const int elem18 = ListElemSizeDwords(18);
		auto gate = [&](int index) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(index);
			if (result == -1)
				return -1;
			if (result == 1)
				return -2;
			return 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(15);
			slots = &thread->CurrentLocalSlot(0);
			if (parameters[0x124 / sizeof(uint32_t)] != 0)
				goto CLEANUP;
			slots[0] = 1;
			slots[1] = -1;
			slots[2] = -1;
			const int cache5B4 = (int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)];
			slots[3] = cache5B4;
			if (cache5B4 != 0)
				goto FINAL;
			{
				const void* storage = holderStorage(0);
				int count = storage ? RawListCount(storage, elem65) - 1 : -1;
				slots[3] = 0;
				if (slots[3] <= count)
				{
					for (;;)
					{
						node->_86B4B0(3);
						Node* elem = RawListElemNode(storage, slots[3], elem65);
						if (elem)
						{
							slots[4] = 0;
							uint32_t pollWord = 0;
							PollWord_86A6A0(paramNode(0x50), 0x1F2, pollWord);
							if (pollWord == 0)
								slots[4] = 3;
							PollWord_86A6A0(paramNode(0x54), 0x1F2, pollWord);
							if (pollWord == 0)
								slots[4] = 4;
							if (slots[4] == 0)
							{
								if (parameters[0x68 / sizeof(uint32_t)] == 0 && slots[1] < 0)
									slots[4] = 3;
								if (parameters[0x6C / sizeof(uint32_t)] == 0 && slots[2] < 0)
									slots[4] = 4;
								if (slots[4] == 0)
								{
									if (slots[1] < 0)
										slots[4] = 3;
									if (slots[2] < 0)
										slots[4] = 4;
								}
							}
							if (slots[4] == 3)
								slots[1] = slots[3];
							if (slots[4] == 4)
								slots[2] = slots[3];
						}
						slots[3] += 1;
						node->_86B4B0(3);
						count = storage ? RawListCount(storage, elem65) - 1 : -1;
						if (!(slots[3] <= count))
							break;
					}
				}
			}
			slots[5] = 0;
			{
				int flag6;
				if (parameters[0x68 / sizeof(uint32_t)] != 0)
				{
					flag6 = 1;
				}
				else
				{
					uint32_t pollWord = 0;
					PollWord_86A6A0(paramNode(0x50), 0x1F2, pollWord);
					flag6 = (slots[1] >= 0 && pollWord != 0) ? 1 : 0;
				}
				slots[6] = flag6;
				int flag7;
				if (parameters[0x6C / sizeof(uint32_t)] != 0)
				{
					flag7 = 1;
				}
				else
				{
					uint32_t pollWord = 0;
					PollWord_86A6A0(paramNode(0x54), 0x1F2, pollWord);
					flag7 = (slots[2] >= 0 && pollWord != 0) ? 1 : 0;
				}
				slots[7] = flag7;

				int flag5 = 0;
				{
					uint32_t poll50 = 0, poll54 = 0;
					PollWord_86A6A0(paramNode(0x50), 0x1F2, poll50);
					bool decided = false;
					if (slots[1] >= 0 && poll50 != 0)
					{
						flag5 = 1;
						decided = true;
					}
					if (!decided)
					{
						PollWord_86A6A0(paramNode(0x54), 0x1F2, poll54);
						if (slots[2] >= 0 && poll54 != 0)
							flag5 = 1;
					}
				}
				slots[5] = flag5;
			}
			if (slots[5] != 0)
			{
				float value = 0.0f;
				PollFloat_86A6A0(paramNode(0x50), 0x1E2, value);
				slotF(8) = value;
				slotF(9) = value;
				if (slots[6] == 0)
					slotF(9) = 0.0f;
				PollFloat_86A6A0(paramNode(0x54), 0x1E2, value);
				slotF(10) = value;
				slotF(11) = value;
				if (slots[7] == 0)
					slotF(11) = 0.0f;
				slotF(12) = 1.0f;
			}
			goto TIMER1;
		}

		case 1:
		case 2:
		{
			{ const int gateResult = gate(2); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto TIMER1;
		}

		case 3:
		{
			{ const int gateResult = gate(3); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT1_NEG_CHECK;
		}

		default:
			if (thread->GetCurrentStackElement()->m_Current > 26)
				goto CLEANUP;
			break;
		}

		//  States 4..26 fall through in native order; each is
		//  entered here only from the case labels below via
		//  goto chain (see HANDLER_4BA960_DISPATCH).
		goto DISPATCH;

	TIMER1:
		if (!(slotF(12) > 0.0f))
		{
			slots[6] = 0;
			slots[7] = 0;
			goto SLOT1_NEG_CHECK;
		}
		{
			slotF(12) -= Scene::TimePassed * 5.0f;
			if (slotF(12) < 0.0f)
				slotF(12) = 0.0f;
			float value = (1.0f - slotF(12)) * slotF(9) + slotF(8) * slotF(12);
			SetPropFloat_86A6C0(paramNode(0x50), 0x1E2, value);
			value = (1.0f - slotF(12)) * slotF(11) + slotF(10) * slotF(12);
			SetPropFloat_86A6C0(paramNode(0x54), 0x1E2, value);
			thread->GetCurrentStackElement()->m_Current = 1;
			goto FRAMEWAIT;
		}

	SLOT1_NEG_CHECK:
		if (slots[1] < 0)
			goto SLOT2_NEG_CHECK;
		{
			uint32_t pollWord = 0;
			PollWord_86A6A0(paramNode(0x50), 0x1F2, pollWord);
			if (pollWord == 0)
				goto EMITTER_B_TRIGGERS;
			slots[0] = 1;
			if (Node* emitter = paramNode(0x50))
				emitter->TriggerGlobalScript(0x67, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(3); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (slots[0] == 0)
				goto EMITTER_B_TRIGGERS;
			thread->GetCurrentStackElement()->m_Current = 4;
			thread->SetSleepTime(0.1f, false);
			return;
		}

	DISPATCH:
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 4:
		case 5:
			{ const int gateResult = gate(5); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = paramNode(0x50))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			[[fallthrough]];
		case 6:
			{ const int gateResult = gate(6); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto EMITTER_B_TRIGGERS;

		case 7:
			{ const int gateResult = gate(7); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto EMITTER_B_TRIGGERSCRIPT;

		case 8:
			{ const int gateResult = gate(8); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT_SETUP_A;

		case 9:
			{ const int gateResult = gate(9); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT_COPY_A;

		case 10:
			{ const int gateResult = gate(10); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT_POST_A;

		case 11:
			{ const int gateResult = gate(11); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT2_NEG_CHECK;

		case 12:
			{ const int gateResult = gate(12); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT2_SLEEP_CHECK;

		case 13:
		case 14:
			{ const int gateResult = gate(14); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = paramNode(0x54))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			[[fallthrough]];
		case 15:
			{ const int gateResult = gate(15); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto EMITTER_B2_TRIGGERS;

		case 16:
			{ const int gateResult = gate(16); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = paramNode(0x54))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			[[fallthrough]];
		case 17:
			{ const int gateResult = gate(17); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT_SETUP_B;

		case 18:
			{ const int gateResult = gate(18); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT_COPY_B;

		case 19:
			{ const int gateResult = gate(19); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT_POST_B;

		case 20:
			{ const int gateResult = gate(20); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto FADE_OUT;

		case 21:
		case 22:
			{ const int gateResult = gate(22); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto TIMER_A;

		case 23:
		case 24:
			{ const int gateResult = gate(24); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto TIMER_B;

		case 25:
			{ const int gateResult = gate(25); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto FINAL_STORE;

		case 26:
			{ const int gateResult = gate(26); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto CLEANUP;

		default:
			goto CLEANUP;
		}

	EMITTER_B_TRIGGERS:
		if (Node* emitter = paramNode(0x54))
			emitter->TriggerGlobalScript(0x67, nullptr);
	EMITTER_B_TRIGGERSCRIPT:
		{ const int gateResult = gate(7); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
		if (Node* emitter = paramNode(0x54))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(8); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	SLOT_SETUP_A:
		node->_86B4B0(3);
		slots[13] = 0;
		{
			const void* storage = holderStorage(0);
			Node* slotNode = RawListElemNode(storage, slots[1], elem65);
			slots[13] = (int)(uintptr_t)slotNode;
		}
		SoundSlotSet3DEnabled((Node*)(uintptr_t)slots[13], true);
		SetPropWord_86A6C0((Node*)(uintptr_t)slots[13], 0xE2, 1);
		//  native: TriggerScript (0x4D, 0xDE, {0,0}) on slot node
		{
			uint32_t buf[2] = {0, 0};
			Node* slotNode = (Node*)(uintptr_t)slots[13];
			if (slotNode)
				slotNode->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(9); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	SLOT_COPY_A:
		{
			Node* slotNode = (Node*)(uintptr_t)slots[13];
			float value = 0.0f;
			PollFloat_86A6A0(slotNode, 0x1E6, value);
			SetPropFloat_86A6C0(paramNode(0x50), 0x1E6, value);
			PollFloat_86A6A0(slotNode, 0x1DD, value);
			SetPropFloat_86A6C0(paramNode(0x50), 0x1DD, value);
			PollFloat_86A6A0(slotNode, 0x1DC, value);
			SetPropFloat_86A6C0(paramNode(0x50), 0x1DC, value);
		}
		node->_86B4B0(3);
		{
			const void* numberStorage = holderStorage(4);
			const float value = RawListElemFloat(numberStorage, slots[1], elem18);
			SetPropFloat_86A6C0(paramNode(0x50), 0x1E2, value);
		}
		SetPropWord_86A6C0(paramNode(0x50), 0xE2, 1);
		if (Node* emitter = paramNode(0x50))
			emitter->SetParent(node);
		node->_86B4B0(3);
		{
			const void* storage2 = holderStorage(0x14);
			Node* worldNode = RawListElemNode(storage2, slots[1], elem65);
			if (worldNode)
			{
				node->_86B4B0(3);
				Vector4f worldPos;
				worldNode->GetWorldPos(worldPos);
				int posBuf[4] = {*(const int*)&((const float*)&worldPos)[0],
				                 *(const int*)&((const float*)&worldPos)[1],
				                 *(const int*)&((const float*)&worldPos)[2], 0};
				paramNode(0x50)->SetWorldPos(posBuf);
			}
			else
			{
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				else
					zeroVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
				((float*)&zeroVec)[3] = 0.0f;
				paramNode(0x50)->SetPos(zeroVec);
			}
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(10); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	SLOT_POST_A:
		//  AddScriptProperty(4, &1) on emitter A, then
		//  TriggerGlobal 0xE6 (args {slotNode, Cache[0x220]}):
		{
			uint32_t one = 1;
			Node* emitter = paramNode(0x50);
			if (emitter)
				emitter->AddScriptProperty(4, &one);
			uint32_t cacheWord = CacheScriptNode->m_Parameters[0x220 / sizeof(uint32_t)];
			uint32_t buf[2] = {(uint32_t)(uintptr_t)(Node*)(uintptr_t)slots[13], cacheWord};
			if (emitter)
				emitter->TriggerGlobalScript(0xE6, buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(11); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	SLOT2_NEG_CHECK:
		if (slots[2] < 0)
			goto FADE_OUT;
		{
			uint32_t pollWord = 0;
			PollWord_86A6A0(paramNode(0x54), 0x1F2, pollWord);
			if (pollWord == 0)
				goto EMITTER_B2_TRIGGERS;
			slots[0] = 1;
			if (Node* emitter = paramNode(0x54))
				emitter->TriggerGlobalScript(0x67, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(12); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT2_SLEEP_CHECK;
		}

	SLOT2_SLEEP_CHECK:
		if (slots[0] == 0)
			goto EMITTER_B2_TRIGGERS;
		thread->GetCurrentStackElement()->m_Current = 13;
		thread->SetSleepTime(0.1f, false);
		return;

	EMITTER_B2_TRIGGERS:
		if (Node* emitter = paramNode(0x54))
			emitter->TriggerGlobalScript(0x67, nullptr);
		{ const int gateResult = gate(16); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
		if (Node* emitter = paramNode(0x54))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(17); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	SLOT_SETUP_B:
		node->_86B4B0(3);
		{
			const void* storage = holderStorage(0);
			Node* slotNode = RawListElemNode(storage, slots[2], elem65);
			slots[13] = (int)(uintptr_t)slotNode;
		}
		SoundSlotSet3DEnabled((Node*)(uintptr_t)slots[13], true);
		SoundSlotSetGroup((Node*)(uintptr_t)slots[13], 1);
		SetPropWord_86A6C0((Node*)(uintptr_t)slots[13], 0xE2, 1);
		{
			uint32_t buf[2] = {0, 0};
			Node* slotNode = (Node*)(uintptr_t)slots[13];
			if (slotNode)
				slotNode->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(18); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	SLOT_COPY_B:
		{
			Node* slotNode = (Node*)(uintptr_t)slots[13];
			float value = 0.0f;
			PollFloat_86A6A0(slotNode, 0x1E6, value);
			SetPropFloat_86A6C0(paramNode(0x54), 0x1E6, value);
			PollFloat_86A6A0(slotNode, 0x1DD, value);
			SetPropFloat_86A6C0(paramNode(0x54), 0x1DD, value);
			PollFloat_86A6A0(slotNode, 0x1DC, value);
			SetPropFloat_86A6C0(paramNode(0x54), 0x1DC, value);
		}
		node->_86B4B0(3);
		{
			const void* numberStorage = holderStorage(4);
			const float value = RawListElemFloat(numberStorage, slots[2], elem18);
			SetPropFloat_86A6C0(paramNode(0x54), 0x1E2, value);
		}
		SetPropWord_86A6C0(paramNode(0x54), 0xE2, 1);
		if (Node* emitter = paramNode(0x54))
			emitter->SetParent(node);
		node->_86B4B0(3);
		{
			const void* storage2 = holderStorage(0x14);
			Node* worldNode = RawListElemNode(storage2, slots[2], elem65);
			if (worldNode)
			{
				node->_86B4B0(3);
				Vector4f worldPos;
				worldNode->GetWorldPos(worldPos);
				int posBuf[4] = {*(const int*)&((const float*)&worldPos)[0],
				                 *(const int*)&((const float*)&worldPos)[1],
				                 *(const int*)&((const float*)&worldPos)[2], 0};
				paramNode(0x54)->SetWorldPos(posBuf);
			}
			else
			{
				Vector4f zeroVec;
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				else
					zeroVec = Vector4f(0.0f, 0.0f, 0.0f, 0.0f);
				((float*)&zeroVec)[3] = 0.0f;
				paramNode(0x54)->SetPos(zeroVec);
			}
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(19); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	SLOT_POST_B:
		{
			uint32_t one = 1;
			Node* emitter = paramNode(0x54);
			if (emitter)
				emitter->AddScriptProperty(4, &one);
			uint32_t cacheWord = CacheScriptNode->m_Parameters[0x220 / sizeof(uint32_t)];
			uint32_t buf[2] = {(uint32_t)(uintptr_t)(Node*)(uintptr_t)slots[13], cacheWord};
			if (emitter)
				emitter->TriggerGlobalScript(0xE6, buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(20); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	FADE_OUT:
		if (slots[6] != 0)
		{
			float value = 0.0f;
			PollFloat_86A6A0(paramNode(0x50), 0x1E2, value);
			slotF(14) = value;
			slotF(12) = 1.0f;
			goto TIMER_A;
		}
		if (slots[7] == 0)
			goto FINAL;
		{
			float value = 0.0f;
			PollFloat_86A6A0(paramNode(0x54), 0x1E2, value);
			slotF(14) = value;
			slotF(12) = 1.0f;
			goto TIMER_B;
		}

	TIMER_A:
		if (!(slotF(12) > 0.0f))
			goto FADE_OUT_B;
		slotF(12) -= Scene::TimePassed * 5.0f;
		if (slotF(12) < 0.0f)
			slotF(12) = 0.0f;
		SetPropFloat_86A6C0(paramNode(0x50), 0x1E2, slotF(14) * slotF(12));
		thread->GetCurrentStackElement()->m_Current = 0x15;
		goto FRAMEWAIT;

	FADE_OUT_B:
		if (slots[7] == 0)
			goto FINAL;
		{
			float value = 0.0f;
			PollFloat_86A6A0(paramNode(0x54), 0x1E2, value);
			slotF(14) = value;
			slotF(12) = 1.0f;
		}
	TIMER_B:
		if (!(slotF(12) > 0.0f))
			goto FINAL;
		slotF(12) -= Scene::TimePassed * 5.0f;
		if (slotF(12) < 0.0f)
			slotF(12) = 0.0f;
		SetPropFloat_86A6C0(paramNode(0x54), 0x1E2, slotF(14) * slotF(12));
		thread->GetCurrentStackElement()->m_Current = 0x17;
		goto FRAMEWAIT;

	FINAL:
		node->_86B4B0(0x15);
		parameters[0x68 / sizeof(uint32_t)] = (slots[1] >= 0) ? 1 : 0;
		node->_86B4B0(0x16);
		parameters[0x6C / sizeof(uint32_t)] = (slots[2] >= 0) ? 1 : 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_4B9830(thread, 0);
		{ const int gateResult = gate(25); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	FINAL_STORE:
		thread->StoreMethodInformation(&Handler_4BA960, -1, &Local_4BA5F0, node,
		                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
		{ const int gateResult = gate(26); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
		goto CLEANUP;

	FRAMEWAIT:
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	CLEANUP:
		for (int i = 0; i < 15; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: 20-state routing thread handler @0x4C42F0
	//  (thread handler for methods 0xE4/0xE5; jump table
	//  @0x4C4B84; pushed by Local_4C5820): AdjustStackSize(5)
	//  on state 0 (slots 0/1 = 0, setters 0x1E2=0.0 on the three
	//  emitters, Cache params[0x5B4] = thread when
	//  params+0x11C set, journaled Cache _86B4B0(0x14D)); then
	//  TriggerGlobal 0x67 sequence on emitters +0x48/+0x4C/+0x50
	//  gated pop(1..3), Cache params[0x400] list elements
	//  [0]/[1]/[2] into slots 2/3/4 (journaled 0xE0 reads),
	//  journal node (0x45), params+0x128 = 1; SendScript -4
	//  (buf {node, 7, 0.1f, 0, 1}; word3 is never stored
	//  natively -- zeroed port-side) to the Cache chain
	//  params[0x254]/params[0x50] node when any emitter polls
	//  0x1F2 live, gated pop(4) to cleanup/return; the zero
	//  path gates on slot emptiness (journal 0x45 +
	//  params+0x128=0, cleanup) or runs TriggerScript
	//  (0x4A,0xE8) on all emitters, slot-node setters
	//  (0xE2=1, Set3DEnabled(0), TriggerScript (0x4D,0xDE)
	//  with word1 0/1/1) and emitter setters (0xE2=1,
	//  0x1E8=0), gated pop(5..10); slot0 < 3 sleeps forever
	//  (state 11, SetSleepTime(-1,false)); else journal (0x45),
	//  params+0x128=0, and either TriggerGlobal 0xDF on slot
	//  nodes (slot1 set, gated pop(13..15) to cleanup/return)
	//  or AddScriptProperty 4=1 on all emitters +
	//  TriggerScript (0x49,0xE7,{slotNode, Cache +0x234/
	//  +0x238/+0x23C}) + SetParent(node) + Helper_4C38D5,
	//  gated pop(16..19) to cleanup/return. Cleanup:
	//  StackSize -= 5, pop callstack.
	static void Handler_4C42F0(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gate = [&](int index) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(index);
			if (result == -1)
				return -1;
			if (result == 1)
				return -2;
			return 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(5);
			slots = &thread->CurrentLocalSlot(0);
			if (parameters[0x124 / sizeof(uint32_t)] != 0)
				goto CLEANUP;
			slots[0] = 0;
			slots[1] = 0;
			SetPropFloat_86A6C0(paramNode(0x48), 0x1E2, 0.0f);
			SetPropFloat_86A6C0(paramNode(0x4C), 0x1E2, 0.0f);
			SetPropFloat_86A6C0(paramNode(0x50), 0x1E2, 0.0f);
			if (parameters[0x11C / sizeof(uint32_t)] != 0)
			{
				CacheScriptNode->_86B4B0(0x14D);
				CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] =
					(uint32_t)(uintptr_t)thread;
			}
			if (Node* emitter = paramNode(0x48))
				emitter->TriggerGlobalScript(0x67, nullptr);
			{ const int gateResult = gate(1); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = paramNode(0x4C))
				emitter->TriggerGlobalScript(0x67, nullptr);
			{ const int gateResult = gate(2); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = paramNode(0x50))
				emitter->TriggerGlobalScript(0x67, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(3); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto READ_SLOTS;
		}

		case 1:
			{ const int gateResult = gate(1); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = paramNode(0x4C))
				emitter->TriggerGlobalScript(0x67, nullptr);
			{ const int gateResult = gate(2); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = paramNode(0x50))
				emitter->TriggerGlobalScript(0x67, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(3); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto READ_SLOTS;

		case 2:
			{ const int gateResult = gate(2); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = paramNode(0x50))
				emitter->TriggerGlobalScript(0x67, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(3); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto READ_SLOTS;

		case 3:
			{ const int gateResult = gate(3); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto READ_SLOTS;

		case 4:
			goto SEND4_GATE;

		case 5:
			{ const int gateResult = gate(5); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = paramNode(0x48))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			{ const int gateResult = gate(6); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = paramNode(0x4C))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(7); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT_SETTERS;

		case 6:
			{ const int gateResult = gate(6); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = paramNode(0x4C))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(7); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT_SETTERS;

		case 7:
			{ const int gateResult = gate(7); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT_SETTERS;

		case 8:
			{ const int gateResult = gate(8); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			SoundSlotSet3DEnabled((Node*)(uintptr_t)slots[3], false);
			SetPropWord_86A6C0(paramNode(0x4C), 0xE2, 1);
			SetPropWord_86A6C0(paramNode(0x4C), 0x1E8, 0);
			{
				uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 1};
				Node* slotNode = (Node*)(uintptr_t)slots[3];
				if (slotNode)
					slotNode->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
			}
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(9); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT3_SETUP;

		case 9:
			{ const int gateResult = gate(9); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLOT3_SETUP;

		case 10:
			{ const int gateResult = gate(10); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SLEEP_CHECK;

		case 11:
		case 12:
			{ const int gateResult = gate(12); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto RELEASE_SLOTS;

		case 13:
			{ const int gateResult = gate(13); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* slotNode = (Node*)(uintptr_t)slots[3])
				slotNode->TriggerGlobalScript(0xDF, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(14); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* slotNode = (Node*)(uintptr_t)slots[4])
				slotNode->TriggerGlobalScript(0xDF, nullptr);
			{ const int gateResult = gate(15); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto CLEANUP;

		case 14:
			{ const int gateResult = gate(14); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* slotNode = (Node*)(uintptr_t)slots[4])
				slotNode->TriggerGlobalScript(0xDF, nullptr);
			{ const int gateResult = gate(15); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto CLEANUP;

		case 15:
			if (!thread->HasCallStackRef())
				goto CLEANUP;
			{ const int gateResult = gate(15); if (gateResult == -2) return; goto CLEANUP; }

		case 16:
			{ const int gateResult = gate(16); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto EMITTER_B_E7;

		case 17:
			{ const int gateResult = gate(17); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto EMITTER_C_SETUP;

		case 18:
			{ const int gateResult = gate(18); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto HELPER_CALL;

		case 19:
			if (!thread->HasCallStackRef())
				goto CLEANUP;
			{ const int gateResult = gate(19); if (gateResult == -2) return; goto CLEANUP; }

		default:
			goto CLEANUP;
		}

	READ_SLOTS:
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* list400 = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x400 / sizeof(uint32_t)];
			CacheScriptNode->_86B4B0(0xE0);
			slots[2] = (int)RawListElemWord(list400, 0, elemSize);
			CacheScriptNode->_86B4B0(0xE0);
			slots[3] = (int)RawListElemWord(list400, 1, elemSize);
			CacheScriptNode->_86B4B0(0xE0);
			slots[4] = (int)RawListElemWord(list400, 2, elemSize);
		}
		node->_86B4B0(0x45);
		parameters[0x128 / sizeof(uint32_t)] = 1;
		{
			bool anyLive = false;
			uint32_t pollWord = 0;
			PollWord_86A6A0(paramNode(0x48), 0x1F2, pollWord);
			if (pollWord != 0)
			{
				anyLive = true;
			}
			else
			{
				PollWord_86A6A0(paramNode(0x4C), 0x1F2, pollWord);
				if (pollWord != 0)
				{
					anyLive = true;
				}
				else
				{
					PollWord_86A6A0(paramNode(0x50), 0x1F2, pollWord);
					if (pollWord != 0)
						anyLive = true;
				}
			}
			if (!anyLive)
				goto ZERO_PATH;
		}
		{
			Node* chain = ParamNode(CacheScriptNode, 0x254);
			Node* target = ParamNode(chain, 0x50);
			uint32_t buf[5] = {(uint32_t)(uintptr_t)node, 7,
			                   *(const uint32_t*)(const float[]){0.1f}, 0, 1};
			SendScript_869E60(target, -4, buf);
		}

	SEND4_GATE:
		if (!thread->HasCallStackRef())
			goto CLEANUP;
		{ const int gateResult = gate(4); if (gateResult == -2) return; goto CLEANUP; }

	ZERO_PATH:
		if (slots[2] == 0 || slots[3] == 0)
		{
			node->_86B4B0(0x45);
			parameters[0x128 / sizeof(uint32_t)] = 0;
			goto CLEANUP;
		}
		if (slots[4] == 0)
		{
			node->_86B4B0(0x45);
			parameters[0x128 / sizeof(uint32_t)] = 0;
			goto CLEANUP;
		}
		if (Node* emitter = paramNode(0x50))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		{ const int gateResult = gate(5); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
		if (Node* emitter = paramNode(0x48))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		{ const int gateResult = gate(6); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
		if (Node* emitter = paramNode(0x4C))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(7); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	SLOT_SETTERS:
		SetPropWord_86A6C0((Node*)(uintptr_t)slots[2], 0xE2, 1);
		SetPropWord_86A6C0((Node*)(uintptr_t)slots[3], 0xE2, 1);
		SetPropWord_86A6C0((Node*)(uintptr_t)slots[4], 0xE2, 1);
		SoundSlotSet3DEnabled((Node*)(uintptr_t)slots[2], false);
		SetPropWord_86A6C0(paramNode(0x48), 0xE2, 1);
		SetPropWord_86A6C0(paramNode(0x48), 0x1E8, 0);
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 0};
			Node* slotNode = (Node*)(uintptr_t)slots[2];
			if (slotNode)
				slotNode->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(8); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
		SoundSlotSet3DEnabled((Node*)(uintptr_t)slots[3], false);
		SetPropWord_86A6C0(paramNode(0x4C), 0xE2, 1);
		SetPropWord_86A6C0(paramNode(0x4C), 0x1E8, 0);
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 1};
			Node* slotNode = (Node*)(uintptr_t)slots[3];
			if (slotNode)
				slotNode->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(9); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	SLOT3_SETUP:
		SoundSlotSet3DEnabled((Node*)(uintptr_t)slots[4], false);
		SetPropWord_86A6C0(paramNode(0x50), 0xE2, 1);
		SetPropWord_86A6C0(paramNode(0x50), 0x1E8, 0);
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 1};
			Node* slotNode = (Node*)(uintptr_t)slots[4];
			if (slotNode)
				slotNode->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(10); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	SLEEP_CHECK:
		if (slots[0] < 3)
		{
			thread->GetCurrentStackElement()->m_Current = 11;
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		{ const int gateResult = gate(12); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	RELEASE_SLOTS:
		node->_86B4B0(0x45);
		parameters[0x128 / sizeof(uint32_t)] = 0;
		if (slots[1] == 0)
			goto RELEASE_PATH;
		if (Node* slotNode = (Node*)(uintptr_t)slots[2])
			slotNode->TriggerGlobalScript(0xDF, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(13); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
		if (Node* slotNode = (Node*)(uintptr_t)slots[3])
			slotNode->TriggerGlobalScript(0xDF, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(14); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
		if (Node* slotNode = (Node*)(uintptr_t)slots[4])
			slotNode->TriggerGlobalScript(0xDF, nullptr);
		if (!thread->HasCallStackRef())
			goto CLEANUP;
		{ const int gateResult = gate(15); if (gateResult == -2) return; goto CLEANUP; }

	RELEASE_PATH:
		{
			uint32_t one = 1;
			if (Node* emitter = paramNode(0x48))
				emitter->AddScriptProperty(4, &one);
			if (Node* emitter = paramNode(0x4C))
				emitter->AddScriptProperty(4, &one);
			if (Node* emitter = paramNode(0x50))
				emitter->AddScriptProperty(4, &one);
		}
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)slots[2],
			                   CacheScriptNode->m_Parameters[0x234 / sizeof(uint32_t)]};
			if (Node* emitter = paramNode(0x50))
				emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(16); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	EMITTER_B_E7:
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)slots[3],
			                   CacheScriptNode->m_Parameters[0x238 / sizeof(uint32_t)]};
			if (Node* emitter = paramNode(0x4C))
				emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(17); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	EMITTER_C_SETUP:
		if (Node* emitter = paramNode(0x50))
			emitter->SetParent(node);
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)slots[4],
			                   CacheScriptNode->m_Parameters[0x23C / sizeof(uint32_t)]};
			if (Node* emitter = paramNode(0x48))
				emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
		}
		{ const int gateResult = gate(18); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	HELPER_CALL:
		ScriptThread::CurrentScriptNode = node;
		Helper_4C38D5(thread, 0);
		if (!thread->HasCallStackRef())
			goto CLEANUP;
		{ const int gateResult = gate(19); if (gateResult == -2) return; goto CLEANUP; }

	CLEANUP:
		for (int i = 0; i < 5; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: main 9-state thread handler @0x4C5900 (thread
	//  handler for most methods; jump table @0x4C5BB4):
	//  AdjustStackSize(80) on state 0 allocates slot frame
	//  (slot1 s_genericres struct, slots 6/10/20 list(entity)
	//  values via ReturnNew) and zeroes property 0x1E2 on
	//  params+0x48/+0x4C/+0x50/+0x54, then common epilogue.
	//  States 1/2 gate pop(2); 4/5 gate pop(5) then GetScene
	//  (+0x5C == 2 skips Helper_4C56C0) and gate pop(6) into
	//  state=7 + SetSleepTime(0.1f); 6 enters at pop(6) gate;
	//  7/8 gate pop(8) into params+0x80 check: zero -> state=1
	//  + SetSleepTime(1.0f), else Helper_4C3C90 into slot79,
	//  gate pop(3), slot79 > 0 -> state=4 + SetSleepTime(
	//  slot79) else the 4/5 body; state 3 enters at pop(3).
	//  Cleanup frees slot1/slot6/slot10/slot20, StackSize -=
	//  80, pops callstack.
	static void Handler_4C5900(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&slots[index]);
		};
		auto gate = [&](int index) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(index);
			if (result == -1)
				return -1;
			if (result == 1)
				return -2;
			return 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(0x50);
			slots = &thread->CurrentLocalSlot(0);
			GenericResReturnNew((uint32_t&)slots[1]);
			EntityListReturnNew((uint32_t&)slots[6]);
			EntityListReturnNew((uint32_t&)slots[10]);
			EntityListReturnNew((uint32_t&)slots[20]);
			SetPropFloat_86A6C0(ParamNode(node, 0x48), 0x1E2, 0.0f);
			SetPropFloat_86A6C0(ParamNode(node, 0x4C), 0x1E2, 0.0f);
			SetPropFloat_86A6C0(ParamNode(node, 0x50), 0x1E2, 0.0f);
			SetPropFloat_86A6C0(ParamNode(node, 0x54), 0x1E2, 0.0f);
			goto EPILOGUE_COMMON;
		}

		case 1:
		case 2:
		{
			const int gateResult = gate(2);
			if (gateResult == -2)
				return;
			if (gateResult == -1)
				goto CLEANUP;
			goto EPILOGUE_COMMON;
		}

		case 3:
		{
			const int gateResult = gate(3);
			if (gateResult == -2)
				return;
			if (gateResult == -1)
				goto CLEANUP;
			goto TIMER_CHECK;
		}

		case 4:
		case 5:
		{
			const int gateResult = gate(5);
			if (gateResult == -2)
				return;
			if (gateResult == -1)
				goto CLEANUP;
			goto SCENE_BODY;
		}

		case 6:
		{
			const int gateResult = gate(6);
			if (gateResult == -2)
				return;
			if (gateResult == -1)
				goto CLEANUP;
			goto SLEEP07;
		}

		case 7:
		case 8:
			{ const int gateResult = gate(8); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto EPILOGUE_COMMON;

		default:
			goto CLEANUP;
		}

	EPILOGUE_COMMON:
		if (parameters[0x80 / sizeof(uint32_t)] == 0)
		{
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(1.0f, false);
			return;
		}
		{
			ScriptThread::CurrentScriptNode = node;
			float out = 0.0f;
			Helper_4C3C90(thread, &out);
			slotF(79) = out;
		}
		{ const int gateResult = gate(3); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	TIMER_CHECK:
		if (slotF(79) > 0.0f)
		{
			thread->GetCurrentStackElement()->m_Current = 4;
			thread->SetSleepTime(slotF(79), false);
			return;
		}

	SCENE_BODY:
		{
			Entity* scene = node->GetScene();
			const int sceneField = scene ? *(const int*)((const char*)scene + 0x5C) : 0;
			if (sceneField == 2)
				goto SLEEP07;
			ScriptThread::CurrentScriptNode = node;
			Helper_4C56C0(thread, 0);
			const int gateResult = gate(6);
			if (gateResult == -2)
				return;
			if (gateResult == -1)
				goto CLEANUP;
		}

	SLEEP07:
		thread->GetCurrentStackElement()->m_Current = 7;
		thread->SetSleepTime(0.1f, false);
		return;

	CLEANUP:
		GenericResDelete((uint32_t&)slots[1]);
		EntityListDeleteWord((uint32_t&)slots[6]);
		EntityListDeleteWord((uint32_t&)slots[10]);
		EntityListDeleteWord((uint32_t&)slots[20]);
		for (int i = 0; i < 0x50; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: init/refresh local @0x4C6D90 (registered local
	//  with types tEntity/Global[255]/tINTEGER; transition
	//  handler stored by State_4C7690): AdjustStackSize(8) on
	//  state 0 (slot1 s_genericres ReturnNew, slot0 = Cache
	//  params[0x5B8], state=1, frame-wait). States 3/4 journal
	//  Cache (0x14E), Cache params[0x5B8] = slot0, then by
	//  Common params[0x84] node params[0x48] params[0x6C]
	//  in {0x12,0x14,0x18,0x19}: poll that node's params[0x58]
	//  node property 4, TriggerGlobal 0x14B on the 0x62D
	//  property node (args word from the trigger buffer),
	//  Cache journal (0x14C) + Cache params[0x5B0] = result,
	//  gate pop(5); Cache params[0x5B0] node TriggerScript
	//  (0x4D,0xDE,{node,0}) gate pop(6), TriggerScript
	//  (0x49,0xE7,{Cache5B0, Cache[0x228]}) on params[0x5C],
	//  gate pop(7) (1 returns); else (value not in set):
	//  params[0x5C] TriggerGlobal 0x67 gate pop(8),
	//  TriggerScript (0x4A,0xE8) gate pop(9), Cache journal
	//  (0x14C) + Cache[0x5B0] re-store. Then Cache[0x5B8]
	//  node TriggerGlobal 0x23B (args {word,0,node}) gate
	//  pop(10). Struct-res scan (slot3 index over the Cache
	//  chain params[0x254]/params[0x40] list at +0x14, outer
	//  slot at elem403*3*8 in the [[W+4]+4] buffer, inner
	//  Global[336] list; raw reads): Clone element into
	//  slot1, poll 0x62D on word0, TriggerGlobal 0x141
	//  (args {1}), journaled gate pop(11) per element.
	//  Entity-list sweep (slot5 over params+0x12C): poll
	//  0x62D, TriggerGlobal 0x141 (args {1}), gate pop(12).
	//  Cache params[0x2A8] list sweep (slot7): journal (0)
	//  on its params[4] node, TriggerGlobal 0xDB per element,
	//  gate pop(13); SendScript -17 to Common[0x84] params
	//  [0x70] node, gate pop(14); vol group 0 from Cache
	//  params[0x398] prop 0xD; StoreMethodInformation(-1)
	//  pairing Local_4C6D90 -> Local_4C5820 when Cache
	//  params[0x5B4] > 0 (and params[0xC4]/[0x5C0] guards),
	//  gate pop(15); else node TriggerGlobal 0x2A7 (args
	//  {Cache[0x5AC], Cache[0x5AC]}) gate pop(16). Cleanup:
	//  GenericResDelete slot1, StackSize -= 8, pop.
	static void Local_4C6D90(ScriptThread* thread)
	{
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto gate = [&](int index) -> int
		{
			if (!thread->HasCallStackRef())
				return 0;
			const int result = thread->PopFromStackAndSetCurrent(index);
			if (result == -1)
				return -1;
			if (result == 1)
				return -2;
			return 0;
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(8);
			slots = &thread->CurrentLocalSlot(0);
			GenericResReturnNew((uint32_t&)slots[1]);
			slots[0] = (int)CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)];
			thread->GetCurrentStackElement()->m_Current = 1;
			goto FRAMEWAIT;

		case 1:
		case 2:
			{ const int gateResult = gate(2); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			thread->GetCurrentStackElement()->m_Current = 3;
			goto FRAMEWAIT;

		case 3:
		case 4:
			{ const int gateResult = gate(4); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto BODY34;

		case 5:
			{ const int gateResult = gate(5); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto CACHE5B0_PATH;

		case 6:
			{ const int gateResult = gate(6); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto PARAMS5C_E7;

		case 7:
			if (!thread->HasCallStackRef())
				goto CACHE5B8_SEND;
			{ const int gateResult = gate(7); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto CACHE5B8_SEND;

		case 8:
			{ const int gateResult = gate(8); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = ParamNode(node, 0x5C))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(9); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto CACHE_JOURNAL_5B0;

		case 9:
			{ const int gateResult = gate(9); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto CACHE_JOURNAL_5B0;

		case 10:
			{ const int gateResult = gate(10); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SCAN1_INIT;

		case 11:
			{ const int gateResult = gate(11); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SCAN1_HEAD;

		case 12:
			{ const int gateResult = gate(12); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SCAN2_HEAD;

		case 13:
			{ const int gateResult = gate(13); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SCAN3_HEAD;

		case 14:
			{ const int gateResult = gate(14); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto VOL_BLOCK;

		case 15:
			if (!thread->HasCallStackRef())
				goto CLEANUP;
			{ const int gateResult = gate(15); if (gateResult == -2) return; goto CLEANUP; }

		case 16:
			if (!thread->HasCallStackRef())
				goto CLEANUP;
			{ const int gateResult = gate(16); if (gateResult == -2) return; goto CLEANUP; }

		default:
			goto CLEANUP;
		}

	BODY34:
		CacheScriptNode->_86B4B0(0x14E);
		CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] = (uint32_t)slots[0];
		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* common48 = ParamNode(common84, 0x48);
			const int field6C = common48 && common48->m_Parameters
				? (int)common48->m_Parameters[0x6C / sizeof(uint32_t)] : 0;
			if (field6C == 0x12 || field6C == 0x14 || field6C == 0x18 || field6C == 0x19)
				goto MODE_SET_PATH;
		}
		goto MODE_CLEAR_PATH;

	MODE_SET_PATH:
		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* pollNode = ParamNode(common84, 0x58);
			uint32_t pollWord = 0;
			PollWord_869E80(pollNode, 4, pollWord);
			if (pollWord == 0)
				goto CACHE5B0_PATH;
			uint32_t pollNodeWord = 0;
			PollWord_869E80(pollNode, 4, pollNodeWord);
			Node* pollNode2 = (Node*)(uintptr_t)pollNodeWord;
			uint32_t propNodeWord = 0;
			PollWord_86A6A0(pollNode2, 0x62D, propNodeWord);
			//  Native this = the 0x62D poll result word; the
			//  args buffer is an uninitialised stack slot
			//  (zeroed port-side) whose word is stored to
			//  Cache params[0x5B0] after the trigger.
			uint32_t buf = 0;
			if (Node* triggerNode = (Node*)(uintptr_t)propNodeWord)
				triggerNode->TriggerGlobalScript(0x14B, &buf);
			CacheScriptNode->_86B4B0(0x14C);
			CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)] = buf;
		}
		{ const int gateResult = gate(5); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
		goto CACHE5B0_PATH;

	MODE_CLEAR_PATH:
		{
			Node* cache5B0 = ParamNode(CacheScriptNode, 0x5B0);
			if (!cache5B0)
				goto CACHE5B8_SEND;
			if (Node* emitter = ParamNode(node, 0x5C))
				emitter->TriggerGlobalScript(0x67, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(8); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			if (Node* emitter = ParamNode(node, 0x5C))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(9); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto CACHE_JOURNAL_5B0;
		}

	CACHE_JOURNAL_5B0:
		CacheScriptNode->_86B4B0(0x14C);
		CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)] =
			CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)];
		goto CACHE5B8_SEND;

	CACHE5B0_PATH:
		{
			Node* cache5B0 = ParamNode(CacheScriptNode, 0x5B0);
			if (!cache5B0)
				goto CACHE5B8_SEND;
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 0};
			cache5B0->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(6); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	PARAMS5C_E7:
		{
			Node* cache5B0 = ParamNode(CacheScriptNode, 0x5B0);
			uint32_t buf[2] = {(uint32_t)(uintptr_t)cache5B0,
			                   CacheScriptNode->m_Parameters[0x228 / sizeof(uint32_t)]};
			if (Node* emitter = ParamNode(node, 0x5C))
				emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(7); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	CACHE5B8_SEND:
		{
			Node* cache5B8 = ParamNode(CacheScriptNode, 0x5B8);
			if (!cache5B8)
				goto SCAN1_INIT;
			uint32_t buf[3] = {CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)],
			                   0, (uint32_t)(uintptr_t)node};
			node->TriggerGlobalScript(0x23B, buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(10); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	SCAN1_INIT:
		slots[3] = -1;
		GenericResDelete((uint32_t&)slots[1]);
		GenericResReturnNew((uint32_t&)slots[1]);

	SCAN1_HEAD:
		{
			Node* chain254 = ParamNode(CacheScriptNode, 0x254);
			Node* chain40 = ParamNode(chain254, 0x40);
			uint32_t listWord = chain40 && chain40->m_Parameters
				? chain40->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
			if (chain40)
				chain40->_86B4B0(4);
			slots[3] += 1;
			const int elem403 = ListElemSizeDwords(403);
			const int elem336 = ListElemSizeDwords(336);
			char* outerBuf = RawListBuffer((const void*)(uintptr_t)listWord);
			const void* outerSlot = (outerBuf && elem403 > 0)
				? *(void**)(outerBuf + (size_t)elem403 * 3 * 8) : nullptr;
			const int count = RawListCount(outerSlot, elem336);
			if (slots[3] >= count)
				goto SCAN2_INIT;
			GenericResDelete((uint32_t&)slots[1]);
			char* innerBuf = RawListBuffer(outerSlot);
			if (innerBuf && elem336 > 0)
			{
				const uint32_t* elemWords = (const uint32_t*)(innerBuf + (size_t)elem336 * (size_t)slots[3] * 4);
				GenericResCloneWords(elemWords, (uint32_t&)slots[1]);
				uint32_t* structBuf = (uint32_t*)(uintptr_t)slots[1];
				uint32_t word0 = structBuf ? structBuf[0] : 0;
				slots[2] = (int)word0;
				if (word0 != 0)
				{
					uint32_t propWord = 0;
					PollWord_86A6A0((Node*)(uintptr_t)word0, 0x62D, propWord);
					uint32_t buf = 1;
					if (Node* triggerNode = (Node*)(uintptr_t)propWord)
						triggerNode->TriggerGlobalScript(0x141, &buf);
				}
			}
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(11); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SCAN1_HEAD;
		}

	SCAN2_INIT:
		slots[5] = -1;

	SCAN2_HEAD:
		{
			node->_86B4B0(0x46);
			slots[5] += 1;
			const int elem65 = ListElemSizeDwords(65);
			uint32_t listWord = parameters[0x12C / sizeof(uint32_t)];
			const void* storage = (const void*)(uintptr_t)listWord;
			const int count = RawListCount(storage, elem65);
			if (slots[5] >= count)
				goto SCAN3_INIT;
			Node* elem = RawListElemNode(storage, slots[5], elem65);
			slots[4] = (int)(uintptr_t)elem;
			if (!elem)
				goto SCAN2_HEAD;
			uint32_t propWord = 0;
			PollWord_86A6A0(elem, 0x62D, propWord);
			uint32_t buf = 1;
			if (Node* triggerNode = (Node*)(uintptr_t)propWord)
				triggerNode->TriggerGlobalScript(0x141, &buf);
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(12); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SCAN2_HEAD;
		}

	SCAN3_INIT:
		slots[7] = -1;

	SCAN3_HEAD:
		{
			Node* cache2A8 = ParamNode(CacheScriptNode, 0x2A8);
			uint32_t listWord = cache2A8 && cache2A8->m_Parameters
				? cache2A8->m_Parameters[0x4 / sizeof(uint32_t)] : 0;
			if (cache2A8)
				cache2A8->_86B4B0(0);
			slots[7] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)listWord;
			const int count = RawListCount(storage, elem65);
			if (slots[7] >= count)
				goto SEND_NEG17;
			slots[6] = (int)RawListElemWord(storage, slots[7], elem65);
			{
				Node* elem = (Node*)(uintptr_t)slots[6];
				if (elem)
					elem->TriggerGlobalScript(0xDB, nullptr);
			}
			slots = &thread->CurrentLocalSlot(0);
			{ const int gateResult = gate(13); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }
			goto SCAN3_HEAD;
		}

	SEND_NEG17:
		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* target = ParamNode(common84, 0x70);
			SendScript_869E60(target, -17, nullptr);
		}
		slots = &thread->CurrentLocalSlot(0);
		{ const int gateResult = gate(14); if (gateResult == -2) return; if (gateResult == -1) goto CLEANUP; }

	VOL_BLOCK:
		VolGroup(ParamNode(CacheScriptNode, 0x398), 0xD, 0, 1.0f);
		if ((int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] > 0)
		{
			if (parameters[0xC4 / sizeof(uint32_t)] != 0 &&
			    CacheScriptNode->m_Parameters[0x5C0 / sizeof(uint32_t)] == 0)
				goto CLEANUP;
			thread->StoreMethodInformation(&Local_4C6D90, -1, &Local_4C5820, node,
			                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
			if (!thread->HasCallStackRef())
				goto CLEANUP;
			{ const int gateResult = gate(15); if (gateResult == -2) return; goto CLEANUP; }
		}
		{
			Node* cache5AC = ParamNode(CacheScriptNode, 0x5AC);
			if (!cache5AC)
				goto CLEANUP;
			uint32_t buf[2] = {CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)],
			                   CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)]};
			node->TriggerGlobalScript(0x2A7, buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		if (!thread->HasCallStackRef())
			goto CLEANUP;
		{ const int gateResult = gate(16); if (gateResult == -2) return; goto CLEANUP; }

	FRAMEWAIT:
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	CLEANUP:
		GenericResDelete((uint32_t&)slots[1]);
		for (int i = 0; i < 8; ++i)
			thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state handler for method 0x13A
	//  (@0x4B9EA0, objdump): runs Helper_4B91D0 (script init:
	//  emitter finds, vol groups, number-list seeding), then
	//  when thread+0x3C is clear pairs park handler
	//  Handler_4B9E20 with dispatcher Handler_4B8FD0 via
	//  StoreMethodInformation (@48CE10: field_4=0) on the node
	//  with this script (native dummy [0xA3B880] =
	//  GlobalScriptsArray[55], resolved here by name as in
	//  camera_system). Always ends with DecreaseStateMessageCount.
	static void State_4B9EA0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;

		Helper_4B91D0(thread, 0);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_4B9E20, 0, &Handler_4B8FD0,
			                               node,
			                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x13B
	//  (@0x4B9EE0, objdump): zeroes thread local slot 0
	//  ([[thread+8]+4][CurrentLocalOffset] = 0), then tail
	//  DecreaseStateMessageCount.
	static void State_4B9EE0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x13C
	//  (@0x4B9F00, objdump): re-parents the eight emitter nodes
	//  (params+0x48..0x64) to this node when their parent is
	//  null or tagged for unload (GetIsTaggedForUnload
	//  @88D490); when Cache params[0x5AC] is tagged, triggers
	//  0x67/(0x4A,0xE8) on params+0x60/+0x64 (gated to the
	//  Decrease tail), registers its parent name on Cache
	//  (AddProperty 0x151/0x152 via Global[184]), journals
	//  0x4/0xA/0x1D/0x1B clearing params+0x24/+0x3C/+0x88/
	//  +0x80 and Cache +0x5B8/+0x5AC (journaled 0x14E/0x14B);
	//  then journals 0x2F/0x30/0x46 clearing params+0xD0/+0xD4,
	//  filters params+0x12C list(entity) through
	//  FilterListPairEraseTaggedForUnload (@62F430 reverse
	//  variant, pair={0,word} under CommonScriptNode) and
	//  deletes/stores it back (journaled 0x46, gated);
	//  ClearNodePairIfTaggedForUnload (@629490) on Cache
	//  +0x5B8 (journaled 0x14E), params+0xD8 (0x31), +0xDC
	//  (0x32), +0xE0 (0x33), +0xF4 (0x38), each gated; filters
	//  Cache +0x5BC list (journaled 0x14F, AddProperty 0x14F
	//  of the clone, Delete the clone slot); journals (2)x2,
	//  filters params+0x1C holder field0 list in place;
	//  journals (0x3B), params+0x100 = 1. Always ends with
	//  DecreaseStateMessageCount.
	static void State_4B9F00(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};

		for (int k = 0; k < 8; ++k)
		{
			Node* emitter = paramNode(0x48 + k * 4);
			if (!emitter)
				continue;
			Node* parent = emitter->m_Parent;
			if (parent && !parent->GetIsTaggedForUnload())
				continue;
			emitter->SetParent(node);
		}

		Node* cache5AC = ParamNode(CacheScriptNode, 0x5AC);
		if (cache5AC && cache5AC->GetIsTaggedForUnload())
		{
			if (Node* emitter = paramNode(0x60))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (gatedOut())
				goto DECREASE;
			if (Node* emitter = paramNode(0x64))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (gatedOut())
				goto DECREASE;
			if (Node* emitter = paramNode(0x60))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;
			if (Node* emitter = paramNode(0x64))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;

			{
				Scriptbaked* script184 = (Scriptbaked*)GlobalScriptsArray[184];
				Node* parent = cache5AC->m_Parent;
				const char* name = parent ? parent->GetName() : nullptr;
				uint32_t nameWord = (uint32_t)(uintptr_t)name;
				if (script184)
					script184->AddProperty(CacheScriptNode, 0x152, (const int*)&nameWord);
				if (script184)
					script184->AddProperty(CacheScriptNode, 0x151, (const int*)&nameWord);
			}

			node->_86B4B0(4);
			node->_86B4B0(0xA);
			parameters[0x24 / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x1D);
			parameters[0x3C / sizeof(uint32_t)] = 0;
			node->_86B4B0(0x1B);
			parameters[0x88 / sizeof(uint32_t)] = 0;
			parameters[0x80 / sizeof(uint32_t)] = 0;
			CacheScriptNode->_86B4B0(0x14E);
			CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] = 0;
			CacheScriptNode->_86B4B0(0x14B);
			CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] = 0;
		}

		node->_86B4B0(0x2F);
		node->_86B4B0(0x30);
		parameters[0xD0 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x46);
		parameters[0xD4 / sizeof(uint32_t)] = 0;
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, parameters[0x12C / sizeof(uint32_t)]};
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			node->_86B4B0(0x46);
			EntityListDeleteWord(parameters[0x12C / sizeof(uint32_t)]);
			parameters[0x12C / sizeof(uint32_t)] = pair[0];
		}
		if (gatedOut())
			goto DECREASE;

		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			CacheScriptNode->_86B4B0(0x14E);
			CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] = pair[0];
		}
		if (gatedOut())
			goto DECREASE;

		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, parameters[0xD8 / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(0x31);
			parameters[0xD8 / sizeof(uint32_t)] = pair[0];
		}
		if (gatedOut())
			goto DECREASE;

		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, parameters[0xDC / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(0x32);
			parameters[0xDC / sizeof(uint32_t)] = pair[0];
		}
		if (gatedOut())
			goto DECREASE;

		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, parameters[0xE0 / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(0x33);
			parameters[0xE0 / sizeof(uint32_t)] = pair[0];
		}
		if (gatedOut())
			goto DECREASE;

		{
			CacheScriptNode->_86B4B0(0x14F);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)]};
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			Scriptbaked* script184 = (Scriptbaked*)GlobalScriptsArray[184];
			uint32_t resultWord = pair[0];
			if (script184)
				script184->AddProperty(CacheScriptNode, 0x14F, (const int*)&resultWord);
			EntityListDeleteWord(resultWord);
		}
		if (gatedOut())
			goto DECREASE;

		node->_86B4B0(2);
		node->_86B4B0(2);
		{
			uint32_t holderWord = parameters[0x1C / sizeof(uint32_t)];
			uint32_t* holder = (uint32_t*)(uintptr_t)holderWord;
			uint32_t listWord = holder ? holder[0] : 0;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, listWord};
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			EntityListDeleteWord(listWord);
			if (holder)
				holder[0] = pair[0];
		}
		if (gatedOut())
			goto DECREASE;

		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {0, parameters[0xF4 / sizeof(uint32_t)]};
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0(0x38);
			parameters[0xF4 / sizeof(uint32_t)] = pair[0];
		}
		if (gatedOut())
			goto DECREASE;

		node->_86B4B0(0x3B);
		parameters[0x100 / sizeof(uint32_t)] = 1;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x1C4
	//  (@0x4BA450, objdump): journals _86B4B0(0x46), op7
	//  index-of args[0] in the params+0x12C list(entity); when
	//  absent (< 0), journals _86B4B0(0x46) again and op9
	//  push_backs args[0] onto that list (Global[65] ops).
	//  Ends with DecreaseStateMessageCount.
	static void State_4BA450(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const uint32_t valueWord = args ? *(const uint32_t*)args : 0;

		node->_86B4B0(0x46);
		int index = -1;
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			uint32_t listWord = parameters[0x12C / sizeof(uint32_t)];
			uint32_t val = valueWord;
			int* pp[3] = { &index, (int*)&val, (int*)&listWord };
			if (listType && listWord)
				listType->PerformOperation(7, pp);
		}
		if (index < 0)
		{
			node->_86B4B0(0x46);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			uint32_t listWord = parameters[0x12C / sizeof(uint32_t)];
			int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&listWord };
			if (listType && listWord)
				listType->PerformOperation(9, pp);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x4A2
	//  (@0x4BA4E0, objdump): SetVolModifierOnGroup (@0x485870
	//  on tBuiltin) for groups 0..3 with float args[0..3].
	//  Ends with DecreaseStateMessageCount.
	static void State_4BA4E0(ScriptThread* thread, void* args)
	{
		const float* values = (const float*)args;
		for (int group = 0; group < 4; ++group)
		{
			if (!tBuiltin)
				break;
			const float value = values ? values[group] : 0.0f;
			int buf[2] = {group, *(const int*)&value};
			tBuiltin->SetVolModifierOnGroup(buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0xE5
	//  (@0x4BA590, objdump): increments thread local slot 0;
	//  when it reaches 3, clears Sleeping and sets WaitForFrame
	//  -1 ([thread+0x34] bit24 clear, [thread+0x30] = -1). Tail
	//  DecreaseStateMessageCount. (Thread handler @4C42F0.)
	static void State_4BA590(ScriptThread* thread, void*)
	{
		int& slot = thread->CurrentLocalSlot(0);
		slot += 1;
		if (slot == 3)
			thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0xE4
	//  (@0x4BA5D0, objdump): increments thread local slot 0
	//  and sets slot 1 = 1. Tail DecreaseStateMessageCount.
	//  (Thread handler @4C42F0.)
	static void State_4BA5D0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) += 1;
		thread->CurrentLocalSlot(1) = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x384
	//  (@0x4BB8C0, objdump): zeroes thread local slot 0, clears
	//  Sleeping and sets WaitForFrame -1. Tail
	//  DecreaseStateMessageCount. (Thread handler @4BA960.)
	static void State_4BB8C0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x23E
	//  (@0x4BEEA0, objdump): Cache journal _86B4B0(0x14D),
	//  Cache params[0x5B4] = thread word, zero setters 0x1E2
	//  and AddScriptProperty 4=1 on emitters
	//  params+0x48/+0x4C/+0x50/+0x54, then TriggerGlobal 0x67
	//  on each (gated to Decrease on thread+0x3C).
	static void State_4BEEA0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};

		CacheScriptNode->_86B4B0(0x14D);
		CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)thread;
		for (int k = 0; k < 4; ++k)
			SetPropFloat_86A6C0(paramNode(0x48 + k * 4), 0x1E2, 0.0f);
		{
			uint32_t one = 1;
			for (int k = 0; k < 4; ++k)
			{
				Node* emitter = paramNode(0x48 + k * 4);
				if (emitter)
					emitter->AddScriptProperty(4, &one);
			}
		}
		for (int k = 0; k < 4; ++k)
		{
			if (Node* emitter = paramNode(0x48 + k * 4))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasCallStackRef())
				break;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x570
	//  (@0x4BC380, objdump): TriggerGlobal 0x67 on emitters
	//  params+0x4C..+0x64 (gated to Decrease), journals
	//  _86B4B0(0x2F)/(0x30) clearing params+0xD0/+0xD4, the
	//  Cache+0x398 vol groups, setter 0x1E8=0 on params+0x48,
	//  SetParent(node), AddScriptProperty 4=1,
	//  TriggerGlobal 0xE6 (args {args[0], Cache params
	//  [0x218]}) on params+0x48 (gated), TriggerGlobal 0x4F6
	//  on args[0] node. Ends with DecreaseStateMessageCount.
	static void State_4BC380(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};

		for (int k = 0; k < 7; ++k)
		{
			if (Node* emitter = paramNode(0x4C + k * 4))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		node->_86B4B0(0x2F);
		node->_86B4B0(0x30);
		parameters[0xD0 / sizeof(uint32_t)] = 0;
		parameters[0xD4 / sizeof(uint32_t)] = 0;
		VolGroupsCache398();

		Node* emitter48 = paramNode(0x48);
		SetPropWord_86A6C0(emitter48, 0x1E8, 0);
		if (emitter48)
			emitter48->SetParent(node);
		{
			uint32_t one = 1;
			if (emitter48)
				emitter48->AddScriptProperty(4, &one);
		}
		uint32_t buf[2] = {args ? *(const uint32_t*)args : 0,
		                   CacheScriptNode->m_Parameters[0x218 / sizeof(uint32_t)]};
		if (emitter48)
			emitter48->TriggerGlobalScript(0xE6, buf);
		if (!thread->HasCallStackRef())
		{
			Node* argNode = (Node*)(uintptr_t)(args ? *(const uint32_t*)args : 0);
			if (argNode)
				argNode->TriggerGlobalScript(0x4F6, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x385
	//  (@0x4BEFF0, objdump): when Cache params[0x5B4] > 0 and
	//  Cache params[0x400] list element [4] (byte offset
	//  elemSize<<4) is non-zero (journaled Cache _86B4B0(0xE0)
	//  reads): Set3DEnabled(0) on it, TriggerScript
	//  (0x4A,0xE8) on params+0x50 (gated), AddScriptProperty
	//  4=0, and when params+0x124 is zero TriggerScript
	//  (0x4D,0xDE,{params+0x50 word, 0}) on the same element
	//  (third journaled read). Ends with Decrease.
	static void State_4BEFF0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if ((int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] > 0)
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x400 / sizeof(uint32_t)];
			CacheScriptNode->_86B4B0(0xE0);
			Node* elem = RawListElemNode(storage, 4, elemSize);
			if (elem)
			{
				CacheScriptNode->_86B4B0(0xE0);
				elem = RawListElemNode(storage, 4, elemSize);
				SoundSlotSet3DEnabled(elem, false);
				Node* emitter = (Node*)(uintptr_t)parameters[0x50 / sizeof(uint32_t)];
				if (emitter)
					emitter->TriggerScript(0x4A, 0xE8, nullptr);
				if (!thread->HasCallStackRef())
				{
					uint32_t zero = 0;
					if (emitter)
						emitter->AddScriptProperty(4, &zero);
					if (parameters[0x124 / sizeof(uint32_t)] == 0)
					{
						CacheScriptNode->_86B4B0(0xE0);
						elem = RawListElemNode(storage, 4, elemSize);
						uint32_t buf[2] = {parameters[0x50 / sizeof(uint32_t)], 0};
						if (elem)
							elem->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x386
	//  (@0x4BF110, objdump): twin of State_4BEFF0 with emitter
	//  params+0x48 instead of +0x50 (TriggerScript/AddScript-
	//  Property node and 0xDE args word).
	static void State_4BF110(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if ((int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] > 0)
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x400 / sizeof(uint32_t)];
			CacheScriptNode->_86B4B0(0xE0);
			Node* elem = RawListElemNode(storage, 4, elemSize);
			if (elem)
			{
				CacheScriptNode->_86B4B0(0xE0);
				elem = RawListElemNode(storage, 4, elemSize);
				SoundSlotSet3DEnabled(elem, false);
				Node* emitter = (Node*)(uintptr_t)parameters[0x48 / sizeof(uint32_t)];
				if (emitter)
					emitter->TriggerScript(0x4A, 0xE8, nullptr);
				if (!thread->HasCallStackRef())
				{
					uint32_t zero = 0;
					if (emitter)
						emitter->AddScriptProperty(4, &zero);
					if (parameters[0x124 / sizeof(uint32_t)] == 0)
					{
						CacheScriptNode->_86B4B0(0xE0);
						elem = RawListElemNode(storage, 4, elemSize);
						uint32_t buf[2] = {parameters[0x48 / sizeof(uint32_t)], 0};
						if (elem)
							elem->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x382
	//  (@0x4BF230, objdump): TriggerGlobalScript 0x57C with
	//  null args on the current node, then tail
	//  DecreaseStateMessageCount.
	static void State_4BF230(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->TriggerGlobalScript(0x57C, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x433
	//  (@0x4BF250, objdump): thread local slot 21
	//  (CurrentLocalOffset + 0x54 bytes) = 2. Tail
	//  DecreaseStateMessageCount.
	static void State_4BF250(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0x15) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x23F
	//  (@0x4BF920, objdump): journal _86B4B0(0x3B) on the node,
	//  params+0x100 = 0. Tail DecreaseStateMessageCount.
	static void State_4BF920(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x3B);
		node->m_Parameters[0x100 / sizeof(uint32_t)] = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x240
	//  (@0x4BF950, objdump): journal _86B4B0(0x3B) on the node,
	//  params+0x100 = 1. Tail DecreaseStateMessageCount.
	static void State_4BF950(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x3B);
		node->m_Parameters[0x100 / sizeof(uint32_t)] = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x5C1
	//  (@0x4BF870, objdump): for each emitter node
	//  params+0x48..+0x64, when its parent word equals
	//  args[0], SetNoUpdatePos(true) (@0x4B8FB0 raw bitfield
	//  body in SoundEmitterSetNoUpdatePos). Tail
	//  DecreaseStateMessageCount.
	static void State_4BF870(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const uint32_t wanted = args ? *(const uint32_t*)args : 0;
		for (int k = 0; k < 8; ++k)
		{
			Node* emitter = (Node*)(uintptr_t)parameters[(0x48 + k * 4) / sizeof(uint32_t)];
			if (!emitter)
				continue;
			if ((uint32_t)(uintptr_t)emitter->m_Parent == wanted)
				SoundEmitterSetNoUpdatePos(emitter, true);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x53E
	//  (@0x4C0840, objdump): writes thread slots 17/18/19 from
	//  params flags (slot17 = params+0xBC||+0xC0, slot18 =
	//  params+0xD4 > 0, slot19 = params+0xC4 == 1) and stores
	//  to *argsOut (args[0] word) 1 when any flag is set (with
	//  the native fallthrough: slot17 set -> 1, slot18 set ->
	//  1, slot19 clear -> 0, else 1), then Decrease.
	static void State_4C0840(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		const int flag17 = (parameters[0xBC / sizeof(uint32_t)] != 0 ||
		                    parameters[0xC0 / sizeof(uint32_t)] != 0) ? 1 : 0;
		thread->CurrentLocalSlot(17) = flag17;
		const int flag18 = *(const float*)&parameters[0xD4 / sizeof(uint32_t)] > 0.0f ? 1 : 0;
		thread->CurrentLocalSlot(18) = flag18;
		const int flag19 = parameters[0xC4 / sizeof(uint32_t)] == 1 ? 1 : 0;
		thread->CurrentLocalSlot(19) = flag19;

		int* out = (int*)args;
		if (out)
			*out = (flag17 || flag18 || flag19) ? 1 : 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x29C
	//  (@0x4C08E0, objdump): TriggerGlobalScript 0x67 with null
	//  args on the params+0x58 node, then tail
	//  DecreaseStateMessageCount.
	static void State_4C08E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* emitter = ParamNode(node, 0x58);
		if (emitter)
			emitter->TriggerGlobalScript(0x67, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x387
	//  (@0x4C0900, objdump): thread local slot 21 = 2. Tail
	//  DecreaseStateMessageCount.
	static void State_4C0900(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0x15) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x68D
	//  (@0x4C27B0, objdump): TriggerGlobalScript 0x180 on the
	//  current node with args buffer {args[0]}. Tail
	//  DecreaseStateMessageCount.
	static void State_4C27B0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t buf = args ? *(const uint32_t*)args : 0;
		node->TriggerGlobalScript(0x180, &buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x68E
	//  (@0x4C3820, objdump): journals _86B4B0(0x3A), stores
	//  Cache params[0x274] params[0x4] word into params+0xFC,
	//  journals _86B4B0(0x39), params+0xF8 = 1. Tail
	//  DecreaseStateMessageCount.
	static void State_4C3820(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* cache274 = ParamNode(CacheScriptNode, 0x274);
		uint32_t word = (cache274 && cache274->m_Parameters)
			? cache274->m_Parameters[0x4 / sizeof(uint32_t)] : 0;

		node->_86B4B0(0x3A);
		node->_86B4B0(0x39);
		parameters[0xFC / sizeof(uint32_t)] = word;
		parameters[0xF8 / sizeof(uint32_t)] = 1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x2A8
	//  (@0x4C3870, objdump): poll property 0 of args[0] node
	//  (@0x869E80); when zero and Cache params[0x5AC] equals
	//  args[0], journal _86B4B0(0x1D) and params+0x88 = 0.
	//  Ends with DecreaseStateMessageCount.
	static void State_4C3870(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* argNode = (args) ? (Node*)(uintptr_t)*(const uint32_t*)args : nullptr;

		uint32_t pollWord = 0;
		PollWord_869E80(argNode, 0, pollWord);
		if (pollWord == 0 &&
		    CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] ==
		        (args ? *(const uint32_t*)args : 0))
		{
			node->_86B4B0(0x1D);
			parameters[0x88 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x37F
	//  (@0x4C52F0, objdump): journal _86B4B0(0x2F), params
	//  +0xD0 = 0, Helper_4C38D5 via the @0x4C38D0 thunk with
	//  CurrentScriptNode = node. Tail DecreaseStateMessageCount.
	static void State_4C52F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x2F);
		node->m_Parameters[0xD0 / sizeof(uint32_t)] = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_4C38D5(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x381
	//  (@0x4C5330, objdump): journal _86B4B0(0x30), params
	//  +0xD0 = 0, Helper_4C38D5 via the @0x4C38D0 thunk with
	//  CurrentScriptNode = node. Tail DecreaseStateMessageCount.
	static void State_4C5330(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		node->_86B4B0(0x30);
		node->m_Parameters[0xD0 / sizeof(uint32_t)] = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_4C38D5(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x11E
	//  (@0x4C6D60, objdump): StoreMethodInformation (@48CDF0:
	//  field_4=-1) pairing Handler_4B8FD0 -> Handler_4C5900 on
	//  the node with this script (native dummy [0xA3B880] =
	//  GlobalScriptsArray[55], resolved by name). Tail
	//  DecreaseStateMessageCount. (Thread handler @4B8FD0.)
	static void State_4C6D60(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_4B8FD0, -1, &Handler_4C5900, node,
		                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x441
	//  (@0x4C7690, objdump): StoreMethodInformation (@48CE10:
	//  field_4=0) pairing Handler_4C5900 -> Local_4C6D90 on
	//  the node with this script (native dummy [0xA3B880] =
	//  GlobalScriptsArray[55], resolved by name). Tail
	//  DecreaseStateMessageCount.
	static void State_4C7690(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_4C5900, 0, &Local_4C6D90, node,
		                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x12E
	//  (@0x4C0920, objdump): when params+0x124 is zero, Cache
	//  journal _86B4B0(0x14C) and Cache params[0x5B0] = args[0];
	//  poll params+0x5C property 0x1F2 -- nonzero:
	//  TriggerGlobal 0x67 on it; zero: TriggerScript
	//  (0x4D,0xDE,{node,0}) on Cache params[0x5B0] node.
	//  Ends with DecreaseStateMessageCount.
	static void State_4C0920(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if (parameters[0x124 / sizeof(uint32_t)] == 0)
		{
			CacheScriptNode->_86B4B0(0x14C);
			CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)] =
				args ? *(const uint32_t*)(const char*)args : 0;
			//  NOTE: native reads args[0] word at [esp+1c]
			//  (arg2) into ebx.
			Node* emitter = ParamNode(node, 0x5C);
			uint32_t pollWord = 0;
			PollWord_86A6A0(emitter, 0x1F2, pollWord);
			if (pollWord != 0)
			{
				if (emitter)
					emitter->TriggerGlobalScript(0x67, nullptr);
			}
			else
			{
				Node* cache5B0 = ParamNode(CacheScriptNode, 0x5B0);
				uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 0};
				if (cache5B0)
					cache5B0->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x12F
	//  (@0x4C09E0, objdump): TriggerScript (0x4A,0xE8) with
	//  null args on params+0x5C node; when thread+0x3C clear,
	//  Cache journal _86B4B0(0x14C) and Cache params[0x5B0]
	//  = 0. Tail DecreaseStateMessageCount.
	static void State_4C09E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* emitter = ParamNode(node, 0x5C);
		if (emitter)
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		if (!thread->HasCallStackRef())
		{
			CacheScriptNode->_86B4B0(0x14C);
			CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x132
	//  (@0x4C0A30, objdump): TriggerGlobal 0x67 (null args) on
	//  params+0x5C node; when thread+0x3C clear, SetParent
	//  (node) on it. Tail DecreaseStateMessageCount.
	static void State_4C0A30(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Node* emitter = ParamNode(node, 0x5C);
		if (emitter)
			emitter->TriggerGlobalScript(0x67, nullptr);
		if (!thread->HasCallStackRef() && emitter)
			emitter->SetParent(node);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x134
	//  (@0x4C0A70, objdump): Cache journal _86B4B0(0x14C),
	//  Cache params[0x5B0] = args[1]; SetParent(args[0]) and
	//  SetPos(zero vector) on params+0x5C node,
	//  AddScriptProperty 4=0, TriggerScript (0x49,0xE7,
	//  {Cache[0x5B0], Cache[0x228]}) on it. Ends with
	//  DecreaseStateMessageCount.
	static void State_4C0A70(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		const uint32_t* words = (const uint32_t*)args;
		Node* emitter = ParamNode(node, 0x5C);

		CacheScriptNode->_86B4B0(0x14C);
		CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)] = words ? words[1] : 0;
		if (emitter)
			emitter->SetParent((Node*)(uintptr_t)(words ? words[0] : 0));
		if (emitter)
		{
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			emitter->SetPos(zeroVec);
		}
		{
			uint32_t zero = 0;
			if (emitter)
				emitter->AddScriptProperty(4, &zero);
		}
		uint32_t buf[2] = {CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)],
		                   CacheScriptNode->m_Parameters[0x228 / sizeof(uint32_t)]};
		if (emitter)
			emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x135
	//  (@0x4C0B70, objdump): property copies from args to
	//  params+0x5C node: 0x1E2 = args float[0], 0x1E6 = args
	//  float[1], 0xE2 = args word[2], 0x1DC = args float[3],
	//  0x1DD = args float[4] (all CallPropertySetter @0x86A6C0).
	//  Ends with DecreaseStateMessageCount.
	static void State_4C0B70(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		const float* floats = (const float*)args;
		const uint32_t* words = (const uint32_t*)args;
		Node* emitter = ParamNode(node, 0x5C);

		SetPropFloat_86A6C0(emitter, 0x1E2, floats ? floats[0] : 0.0f);
		SetPropFloat_86A6C0(emitter, 0x1E6, floats ? floats[1] : 0.0f);
		{
			const uint32_t wordValue = words ? words[2] : 0;
			SetProp_86A6C0(emitter, 0xE2, &wordValue);
		}
		SetPropFloat_86A6C0(emitter, 0x1DC, floats ? floats[3] : 0.0f);
		SetPropFloat_86A6C0(emitter, 0x1DD, floats ? floats[4] : 0.0f);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x180
	//  (@0x4C0480, objdump): for emitters params+0x48..+0x64,
	//  when emitter word at +0x60 equals args[0],
	//  TriggerGlobal 0x67 (null args) on it, gated to Decrease
	//  on thread+0x3C. Ends with DecreaseStateMessageCount.
	static void State_4C0480(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const uint32_t wanted = args ? *(const uint32_t*)args : 0;

		for (int k = 0; k < 8; ++k)
		{
			Node* emitter = (Node*)(uintptr_t)parameters[(0x48 + k * 4) / sizeof(uint32_t)];
			if (!emitter)
				continue;
			const uint32_t field60 = *(const uint32_t*)((const char*)emitter + 0x60);
			if (field60 != wanted)
				continue;
			emitter->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasCallStackRef())
				break;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: shared body of twins State_4C0120 (0x30A,
	//  emitter parent field +0x40) and State_4C02D0 (0x68B,
	//  emitter field +0x60): thread slot 50 (byte offset
	//  0xC8) starts 0; the first emitter poll (params+0x48
	//  property 0x1F2) result struct is kept in edi -- for
	//  each emitter params+0x48..+0x64, poll 0x1F2 and when
	//  the emitter field word equals [struct+4] and the poll
	//  is non-zero set slot50 = 1; finally *(uint32_t*)
	//  struct = slot50 (native stores through edi). Null
	//  struct guards are port-side (native dereferences).
	static void State30A_68BShared(ScriptThread* thread, int fieldOffset)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);

		slots[0xC8 / sizeof(uint32_t)] = 0;
		Node* firstEmitter = ParamNode(node, 0x48);
		uint32_t firstPoll = 0;
		PollWord_86A6A0(firstEmitter, 0x1F2, firstPoll);
		void* pollStruct = (void*)(uintptr_t)firstPoll;

		for (int k = 0; k < 8; ++k)
		{
			Node* emitter = ParamNode(node, 0x48 + k * 4);
			if (!emitter)
				continue;
			const uint32_t fieldWord = *(const uint32_t*)((const char*)emitter + fieldOffset);
			uint32_t pollWord = 0;
			PollWord_86A6A0(emitter, 0x1F2, pollWord);
			const uint32_t structField = pollStruct
				? *(const uint32_t*)((const char*)pollStruct + 4) : 0;
			if (pollStruct && fieldWord == structField && pollWord != 0)
				slots[0xC8 / sizeof(uint32_t)] = 1;
		}
		if (pollStruct)
			*(uint32_t*)pollStruct = (uint32_t)slots[0xC8 / sizeof(uint32_t)];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x30A
	//  (@0x4C0120, objdump): see State30A_68BShared with
	//  emitter parent field +0x40.
	static void State_4C0120(ScriptThread* thread, void*)
	{
		State30A_68BShared(thread, 0x40);
	}

	//  Purpose: paired state handler for method 0x68B
	//  (@0x4C02D0, objdump): twin of State_4C0120 with emitter
	//  field +0x60 instead of +0x40.
	static void State_4C02D0(ScriptThread* thread, void*)
	{
		State30A_68BShared(thread, 0x60);
	}

	//  Purpose: paired state handler for method 0x23D
	//  (@0x4C0570, objdump): args routing -- args[1]==0:
	//  node TriggerGlobal 0x180 (args {args[0]}); args[0]==0:
	//  node TriggerGlobal 0x17D (args {args[1], 0}). Else
	//  thread slot52 (byte 0xD0) picks the first emitter in
	//  params+0x50/+0x54/+0x48/+0x4C/+0x58 whose 0x1F2 poll
	//  is zero (with params+0x128/+0xC4 conditions); slot52
	//  zero -> TriggerGlobal 0x180 as above. Else slot53
	//  (byte 0xD8) picks the first of params+0x48..+0x58
	//  whose +0x60 word equals args[0]; AddScriptProperty
	//  3 (parent word, or Common params[0x84] when parent is
	//  this node/null slot53), 1 (args[1]), 2 (args[0]) on
	//  slot52 node; TriggerScript (0x4A,0xE8) on it (gated);
	//  TriggerScript (0x4D,0xDE,{slot52,0}) on args[1] node.
	//  Ends with DecreaseStateMessageCount.
	static void State_4C0570(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		const uint32_t* words = (const uint32_t*)args;
		const uint32_t arg0 = words ? words[0] : 0;
		const uint32_t arg1 = words ? words[1] : 0;

		if (parameters[0x124 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (arg1 == 0)
		{
			uint32_t buf = arg0;
			node->TriggerGlobalScript(0x180, &buf);
			thread->DecreaseStateMessageCount();
			return;
		}
		if (arg0 == 0)
		{
			uint32_t buf[2] = {arg1, 0};
			node->TriggerGlobalScript(0x17D, buf);
			thread->DecreaseStateMessageCount();
			return;
		}

		slots[0xD0 / sizeof(uint32_t)] = 0;
		uint32_t pollWord = 0;
		PollWord_86A6A0(ParamNode(node, 0x50), 0x1F2, pollWord);
		if (pollWord == 0 && parameters[0x128 / sizeof(uint32_t)] == 0)
		{
			slots[0xD0 / sizeof(uint32_t)] = parameters[0x50 / sizeof(uint32_t)];
		}
		else
		{
			PollWord_86A6A0(ParamNode(node, 0x54), 0x1F2, pollWord);
			if (pollWord == 0)
			{
				slots[0xD0 / sizeof(uint32_t)] = parameters[0x54 / sizeof(uint32_t)];
			}
			else
			{
				PollWord_86A6A0(ParamNode(node, 0x48), 0x1F2, pollWord);
				if (pollWord == 0 && parameters[0x128 / sizeof(uint32_t)] == 0)
				{
					slots[0xD0 / sizeof(uint32_t)] = parameters[0x48 / sizeof(uint32_t)];
				}
				else
				{
					PollWord_86A6A0(ParamNode(node, 0x4C), 0x1F2, pollWord);
					if (pollWord == 0 &&
					    parameters[0xC4 / sizeof(uint32_t)] == 0 &&
					    parameters[0x128 / sizeof(uint32_t)] == 0)
					{
						slots[0xD0 / sizeof(uint32_t)] = parameters[0x4C / sizeof(uint32_t)];
					}
					else
					{
						PollWord_86A6A0(ParamNode(node, 0x58), 0x1F2, pollWord);
						if (pollWord == 0)
							slots[0xD0 / sizeof(uint32_t)] = parameters[0x58 / sizeof(uint32_t)];
					}
				}
			}
		}

		if (slots[0xD0 / sizeof(uint32_t)] == 0)
		{
			uint32_t buf = arg0;
			node->TriggerGlobalScript(0x180, &buf);
			thread->DecreaseStateMessageCount();
			return;
		}

		slots[0xD8 / sizeof(uint32_t)] = 0;
		for (int k = 0; k < 5; ++k)
		{
			Node* emitter = ParamNode(node, 0x48 + k * 4);
			if (!emitter)
				continue;
			const uint32_t field60 = *(const uint32_t*)((const char*)emitter + 0x60);
			if (field60 == arg0)
				slots[0xD8 / sizeof(uint32_t)] = (int)(uintptr_t)emitter;
		}

		Node* slotNode = (Node*)(uintptr_t)slots[0xD0 / sizeof(uint32_t)];
		Node* slot53Node = (Node*)(uintptr_t)slots[0xD8 / sizeof(uint32_t)];
		//  Native: slot53 null or its parent == node ->
		//  Common params[0x84] word; else parent word.
		uint32_t parentWord = CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)];
		if (slot53Node && slot53Node->m_Parent != node)
			parentWord = (uint32_t)(uintptr_t)slot53Node->m_Parent;

		if (slotNode)
			slotNode->AddScriptProperty(3, &parentWord);
		{
			uint32_t value = arg1;
			if (slotNode)
				slotNode->AddScriptProperty(1, &value);
		}
		{
			uint32_t value = arg0;
			if (slotNode)
				slotNode->AddScriptProperty(2, &value);
		}
		if (slotNode)
			slotNode->TriggerScript(0x4A, 0xE8, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)slotNode, 0};
			Node* arg1Node = (Node*)(uintptr_t)arg1;
			if (arg1Node)
				arg1Node->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x355
	//  (@0x4BEAB0, objdump): slot33 (byte 0x84) = 0; string
	//  compare args[0] (tSTRING op2 vs "") -- equal goes to
	//  the clear path. Finds Music (on Cache params[0x344]
	//  node) and ComboMusic1/2/3 + ComboFinish on it into
	//  slots 34..38 (bytes 0x88..0x98), gated on thread+0x3C
	//  and non-null results; SetGroup(2) on slots 35..38;
	//  op11-assigns Cache params[0x400] list indices
	//  0/1/2/4 = slots 35..38 (journaled Cache (0xE0) reads);
	//  slot33 = 1. Clear path (slot33 zero): op11-assigns
	//  indices 0/1/2/4 = 0. Ends with DecreaseStateMessageCount.
	static void State_4BEAB0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int* slots = &thread->CurrentLocalSlot(0);
		auto findNode = [](Node* context, const char* name) -> Node*
		{
			if (!context)
				return nullptr;
			int findArgs[2] = {0, (int)name};
			context->FindNode_Impl(findArgs);
			return (Node*)(uintptr_t)(uint32_t)findArgs[0];
		};

		slots[0x84 / sizeof(uint32_t)] = 0;
		const char* argString = args ? (const char*)(uintptr_t)*(const uint32_t*)args : nullptr;
		const bool stringsDiffer = !argString || argString[0] != '\0';
		if (stringsDiffer)
		{
			//  Native find chain: slot34 = FindNode(Music
			//  node, args[0] string); slots 35..38 =
			//  FindNode(slot34, "ComboMusic1"/"ComboMusic2"/
			//  "ComboMusic3"/"ComboFinish").
			Node* music = findNode(ParamNode(CacheScriptNode, 0x344), "Music");
			Node* slot34Node = findNode(music, argString);
			slots = &thread->CurrentLocalSlot(0);
			slots[0x88 / sizeof(uint32_t)] = (int)(uintptr_t)slot34Node;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (!slot34Node)
				goto CLEAR_PATH;
			Node* combo1 = findNode(slot34Node, "ComboMusic1");
			slots[0x8C / sizeof(uint32_t)] = (int)(uintptr_t)combo1;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Node* combo2 = findNode(slot34Node, "ComboMusic2");
			slots[0x90 / sizeof(uint32_t)] = (int)(uintptr_t)combo2;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Node* combo3 = findNode(slot34Node, "ComboMusic3");
			slots[0x94 / sizeof(uint32_t)] = (int)(uintptr_t)combo3;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Node* finish = findNode(slot34Node, "ComboFinish");
			slots[0x98 / sizeof(uint32_t)] = (int)(uintptr_t)finish;
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			if (!combo1 || !combo2 || !combo3 || !finish)
				goto CLEAR_PATH;

			SoundSlotSetGroup(combo1, 2);
			SoundSlotSetGroup(combo2, 2);
			SoundSlotSetGroup(combo3, 2);
			SoundSlotSetGroup(finish, 2);

			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			auto assignIndex = [&](int index, uint32_t valueWord)
			{
				CacheScriptNode->_86B4B0(0xE0);
				if (!listType)
					return;
				uint32_t listWord = CacheScriptNode->m_Parameters[0x400 / sizeof(uint32_t)];
				int idx = index;
				uint32_t val = valueWord;
				int* pp[3] = { &idx, (int*)&val, (int*)&listWord };
				listType->PerformOperation(11, pp);
			};
			assignIndex(0, (uint32_t)(uintptr_t)combo1);
			assignIndex(1, (uint32_t)(uintptr_t)combo2);
			assignIndex(2, (uint32_t)(uintptr_t)combo3);
			assignIndex(4, (uint32_t)(uintptr_t)finish);
			slots[0x84 / sizeof(uint32_t)] = 1;
		}

	CLEAR_PATH:
		if (slots[0x84 / sizeof(uint32_t)] == 0)
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			auto assignZero = [&](int index)
			{
				CacheScriptNode->_86B4B0(0xE0);
				if (!listType)
					return;
				uint32_t listWord = CacheScriptNode->m_Parameters[0x400 / sizeof(uint32_t)];
				int idx = index;
				uint32_t val = 0;
				int* pp[3] = { &idx, (int*)&val, (int*)&listWord };
				listType->PerformOperation(11, pp);
			};
			assignZero(0);
			assignZero(1);
			assignZero(2);
			assignZero(4);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x57C
	//  (@0x4BF270, objdump): journal _86B4B0(0x34), params
	//  +0xE4 = -1, slot41 (byte 0xA4) = 0. Exits to Decrease
	//  when Cache params[0x5B8] set, Cache params[0x400] list
	//  element [0] null, or Cache params[0x5B4] <= 0. When
	//  params+0xC0 set: Cache journal (0x14D), Cache[0x5B4]=0,
	//  TriggerGlobal 0x67 on params+0x4C/+0x50 (gated).
	//  Else polls 0x1F2 on params+0x50/+0x48: both live ->
	//  Cache journal (0x14D), Cache[0x5B4] = 4000 (value > 1)
	//  or 1000 (<= 1), TriggerGlobal 0x67 on params+0x48
	//  (or +0x50 for the >1 arm), then +0x4C; either zero ->
	//  Cache journal (0x14D), Cache[0x5B4] = 0, slot42 =
	//  Cache[0x400] element [4], poll(second emitter) --
	//  live: copy 0x1E2 from slot42, setter 0xE2=0,
	//  SetParent, AddScriptProperty 4=1, TriggerScript
	//  (0x49,0xE7,{slot42, Cache[0x22C]}), slot41=1,
	//  TriggerGlobal 0x67 on params+0x48 then +0x4C; dead:
	//  mirrored on the other emitter. Common tail:
	//  TriggerGlobal 0x67 on params+0x4C, Cache[0x5AC]
	//  TriggerGlobal 0x2A7 (args {word}) on node. All gated
	//  to Decrease on thread+0x3C.
	static void State_4BF270(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		uint32_t poll48again = 0;
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};

		node->_86B4B0(0x34);
		parameters[0xE4 / sizeof(uint32_t)] = 0xFFFFFFFF;
		slots[0xA4 / sizeof(uint32_t)] = 0;

		if (CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] != 0)
			goto DECREASE;
		CacheScriptNode->_86B4B0(0xE0);
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x400 / sizeof(uint32_t)];
			if (RawListElemNode(storage, 0, elemSize) == nullptr)
				goto DECREASE;
		}
		if ((int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] <= 0)
			goto DECREASE;

		if (parameters[0xC0 / sizeof(uint32_t)] != 0)
		{
			CacheScriptNode->_86B4B0(0x14D);
			CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] = 0;
			if (Node* emitter = paramNode(0x4C))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (gatedOut())
				goto DECREASE;
			if (Node* emitter = paramNode(0x50))
				emitter->TriggerGlobalScript(0x67, nullptr);
			goto DECREASE;
		}

		{
			uint32_t poll50 = 0, poll48 = 0;
			PollWord_86A6A0(paramNode(0x50), 0x1F2, poll50);
			PollWord_86A6A0(paramNode(0x48), 0x1F2, poll48);
			if (poll50 != 0 && poll48 != 0)
			{
				const int mode = (int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)];
				CacheScriptNode->_86B4B0(0x14D);
				CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] =
					(mode > 1) ? 4000 : 1000;
				Node* first = paramNode(mode > 1 ? 0x48 : 0x50);
				if (first)
					first->TriggerGlobalScript(0x67, nullptr);
				if (gatedOut())
					goto DECREASE;
				goto TAIL_67;
			}
		}

		CacheScriptNode->_86B4B0(0x14D);
		CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] = 0;
		CacheScriptNode->_86B4B0(0xE0);
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x400 / sizeof(uint32_t)];
			slots[0xA8 / sizeof(uint32_t)] = (int)(uintptr_t)RawListElemNode(storage, 4, elemSize);
		}
		PollWord_86A6A0(paramNode(0x48), 0x1F2, poll48again);
		if (poll48again != 0)
		{
			Node* slotNode = (Node*)(uintptr_t)slots[0xA8 / sizeof(uint32_t)];
			float value = 0.0f;
			PollFloat_86A6A0(slotNode, 0x1E2, value);
			SetPropFloat_86A6C0(paramNode(0x50), 0x1E2, value);
			SetPropWord_86A6C0(paramNode(0x50), 0xE2, 0);
			if (Node* emitter = paramNode(0x50))
				emitter->SetParent(node);
			{
				uint32_t one = 1;
				Node* emitter = paramNode(0x50);
				if (emitter)
					emitter->AddScriptProperty(4, &one);
			}
			{
				uint32_t buf[2] = {(uint32_t)(uintptr_t)slotNode,
				                   CacheScriptNode->m_Parameters[0x22C / sizeof(uint32_t)]};
				Node* emitter = paramNode(0x50);
				if (emitter)
					emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
			}
			if (gatedOut())
				goto DECREASE;
			slots = &thread->CurrentLocalSlot(0);
			slots[0xA4 / sizeof(uint32_t)] = 1;
			if (Node* emitter = paramNode(0x48))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (gatedOut())
				goto DECREASE;
			goto TAIL_67;
		}
		else
		{
			Node* slotNode = (Node*)(uintptr_t)slots[0xA8 / sizeof(uint32_t)];
			float value = 0.0f;
			PollFloat_86A6A0(slotNode, 0x1E2, value);
			SetPropFloat_86A6C0(paramNode(0x48), 0x1E2, value);
			SetPropWord_86A6C0(paramNode(0x48), 0xE2, 0);
			if (Node* emitter = paramNode(0x48))
				emitter->SetParent(node);
			{
				uint32_t one = 1;
				Node* emitter = paramNode(0x48);
				if (emitter)
					emitter->AddScriptProperty(4, &one);
			}
			{
				uint32_t buf[2] = {(uint32_t)(uintptr_t)slotNode,
				                   CacheScriptNode->m_Parameters[0x22C / sizeof(uint32_t)]};
				Node* emitter = paramNode(0x48);
				if (emitter)
					emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
			}
			if (gatedOut())
				goto DECREASE;
			slots = &thread->CurrentLocalSlot(0);
			slots[0xA4 / sizeof(uint32_t)] = 1;
			if (Node* emitter = paramNode(0x50))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (gatedOut())
				goto DECREASE;
			goto TAIL_67;
		}

	TAIL_67:
		if (Node* emitter = paramNode(0x4C))
			emitter->TriggerGlobalScript(0x67, nullptr);
		if (gatedOut())
			goto DECREASE;
		if (CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] != 0)
		{
			uint32_t buf = CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)];
			node->TriggerGlobalScript(0x2A7, &buf);
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x613
	//  (@0x4BF670, objdump): poll params+0x48 property 0x1F2;
	//  when live and args[0] equals Common params[0x84],
	//  TriggerGlobal 0x7E on params+0x48 (gated). For each
	//  emitter params+0x48..+0x64 whose parent equals
	//  args[0], TriggerGlobal 0x67 (gated). When args[0]
	//  equals Common params[0x84]: journaled Cache (0xD6)
	//  reads of Cache params[0x3D8] list element [122]
	//  (byte offset elemSize*0x1E8) compared against
	//  params+0x70/+0x74 nodes' +0x60 words -- TriggerGlobal
	//  0x67 on the matching emitter (gated). Ends with
	//  DecreaseStateMessageCount.
	static void State_4BF670(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const uint32_t arg0 = args ? *(const uint32_t*)args : 0;

		uint32_t pollWord = 0;
		PollWord_86A6A0(ParamNode(node, 0x48), 0x1F2, pollWord);
		if (pollWord != 0 &&
		    CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] == arg0)
		{
			if (Node* emitter = ParamNode(node, 0x48))
				emitter->TriggerGlobalScript(0x7E, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		for (int k = 0; k < 8; ++k)
		{
			Node* emitter = ParamNode(node, 0x48 + k * 4);
			if (!emitter)
				continue;
			if ((uint32_t)(uintptr_t)emitter->m_Parent != arg0)
				continue;
			emitter->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		if (CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)] == arg0)
		{
			const int elemSize = ListElemSizeDwords(65);
			Node* emitter70 = ParamNode(node, 0x70);
			uint32_t field70 = emitter70
				? *(const uint32_t*)((const char*)emitter70 + 0x60) : 0;
			CacheScriptNode->_86B4B0(0xD6);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x3D8 / sizeof(uint32_t)];
			if (RawListElemWord(storage, 122, elemSize) == field70)
			{
				if (emitter70)
					emitter70->TriggerGlobalScript(0x67, nullptr);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			Node* emitter74 = ParamNode(node, 0x74);
			uint32_t field74 = emitter74
				? *(const uint32_t*)((const char*)emitter74 + 0x60) : 0;
			CacheScriptNode->_86B4B0(0xD6);
			if (RawListElemWord(storage, 122, elemSize) == field74)
			{
				if (emitter74)
					emitter74->TriggerGlobalScript(0x67, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x28C
	//  (@0x4C2DD0, objdump): TriggerGlobalScript 0x7E with
	//  null args on params+0x70 node, gated to the Decrease
	//  tail on thread+0x3C, then on params+0x74 node. Tail
	//  DecreaseStateMessageCount.
	static void State_4C2DD0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (Node* emitter = ParamNode(node, 0x70))
			emitter->TriggerGlobalScript(0x7E, nullptr);
		if (!thread->HasCallStackRef())
		{
			if (Node* emitter = ParamNode(node, 0x74))
				emitter->TriggerGlobalScript(0x7E, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x294
	//  (@0x4C2E10, objdump): byte-identical twin of
	//  State_4C2DD0 (TriggerGlobal 0x7E on params+0x70 then
	//  +0x74, gated).
	static void State_4C2E10(ScriptThread* thread, void*)
	{
		State_4C2DD0(thread, nullptr);
	}

	//  Purpose: paired state handler for method 0x431
	//  (@0x4C4BE0, objdump): exits to Decrease when Cache
	//  params[0x5B8] set, Cache params[0x400] list element[0]
	//  null (journaled Cache _86B4B0(0xE0)), or params+0xC0
	//  set. Else TriggerGlobal 0x67 on params+0x50 (gated),
	//  Cache journal (0x14D), Cache params[0x5B4] = 2,
	//  Helper_4C38D5 via the @0x4C38D0 thunk. Ends with
	//  DecreaseStateMessageCount.
	static void State_4C4BE0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if (CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] == 0)
		{
			CacheScriptNode->_86B4B0(0xE0);
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x400 / sizeof(uint32_t)];
			if (RawListElemNode(storage, 0, elemSize) &&
			    parameters[0xC0 / sizeof(uint32_t)] == 0)
			{
				if (Node* emitter = ParamNode(node, 0x50))
					emitter->TriggerGlobalScript(0x67, nullptr);
				if (!thread->HasCallStackRef())
				{
					CacheScriptNode->_86B4B0(0x14D);
					CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] = 2;
					ScriptThread::CurrentScriptNode = node;
					Helper_4C38D5(thread, 0);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x432
	//  (@0x4C4C80, objdump): twin of State_4C4BE0 with
	//  emitter params+0x4C and Cache params[0x5B4] = 3.
	static void State_4C4C80(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if (CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] == 0)
		{
			CacheScriptNode->_86B4B0(0xE0);
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x400 / sizeof(uint32_t)];
			if (RawListElemNode(storage, 0, elemSize) &&
			    parameters[0xC0 / sizeof(uint32_t)] == 0)
			{
				if (Node* emitter = ParamNode(node, 0x4C))
					emitter->TriggerGlobalScript(0x67, nullptr);
				if (!thread->HasCallStackRef())
				{
					CacheScriptNode->_86B4B0(0x14D);
					CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] = 3;
					ScriptThread::CurrentScriptNode = node;
					Helper_4C38D5(thread, 0);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x20D
	//  (@0x4C3500, objdump): journaled Cache _86B4B0(0xD6);
	//  slot42 (byte 0xA8) = Cache params[0x3D8] list element
	//  [args[0]] (raw [[W+4]+4] buffer). When args float[1]
	//  > 0: copy 0x1E2 from slot42 to params+0x70, setter
	//  0x1E6 = argsFloat * (slot42 0x1E6 poll), TriggerGlobal
	//  0xDB on params+0x70 (gated), TriggerScript
	//  (0x49,0xE7,{slot42,-1}) on it. Else: TriggerGlobal
	//  0xDB (gated), TriggerGlobal 0xE6 (args {slot42,-1})
	//  on params+0x70. Ends with DecreaseStateMessageCount.
	static void State_4C3500(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int* slots = &thread->CurrentLocalSlot(0);
		const int* indexWords = (const int*)args;
		const float factor = args ? ((const float*)args)[1] : 0.0f;

		CacheScriptNode->_86B4B0(0xD6);
		const int elemSize = ListElemSizeDwords(65);
		const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x3D8 / sizeof(uint32_t)];
		Node* slotNode = RawListElemNode(storage, indexWords ? indexWords[0] : 0, elemSize);
		slots[0xA8 / sizeof(uint32_t)] = (int)(uintptr_t)slotNode;

		Node* emitter = ParamNode(node, 0x70);
		if (factor > 0.0f)
		{
			float value = 0.0f;
			PollFloat_86A6A0(slotNode, 0x1E2, value);
			SetPropFloat_86A6C0(emitter, 0x1E2, value);
			PollFloat_86A6A0(slotNode, 0x1E6, value);
			SetPropFloat_86A6C0(emitter, 0x1E6, factor * value);
			if (emitter)
				emitter->TriggerGlobalScript(0xDB, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t buf[2] = {(uint32_t)(uintptr_t)slotNode, 0xFFFFFFFF};
			if (emitter)
				emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
		}
		else
		{
			if (emitter)
				emitter->TriggerGlobalScript(0xDB, nullptr);
			if (!thread->HasCallStackRef())
			{
				uint32_t buf[2] = {(uint32_t)(uintptr_t)slotNode, 0xFFFFFFFF};
				if (emitter)
					emitter->TriggerGlobalScript(0xE6, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x241
	//  (@0x4C3680, objdump): twin of State_4C3500 with emitter
	//  params+0x74, plus: when the Cache params[0x3D8] element
	//  is non-zero, Set3DEnabled(0) on it before the float
	//  test (zero element goes straight to Decrease).
	static void State_4C3680(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		int* slots = &thread->CurrentLocalSlot(0);
		const int* indexWords = (const int*)args;
		const float factor = args ? ((const float*)args)[1] : 0.0f;

		CacheScriptNode->_86B4B0(0xD6);
		const int elemSize = ListElemSizeDwords(65);
		const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x3D8 / sizeof(uint32_t)];
		Node* slotNode = RawListElemNode(storage, indexWords ? indexWords[0] : 0, elemSize);
		slots[0xA8 / sizeof(uint32_t)] = (int)(uintptr_t)slotNode;
		if (!slotNode)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SoundSlotSet3DEnabled(slotNode, false);

		Node* emitter = ParamNode(node, 0x74);
		if (factor > 0.0f)
		{
			float value = 0.0f;
			PollFloat_86A6A0(slotNode, 0x1E2, value);
			SetPropFloat_86A6C0(emitter, 0x1E2, value);
			PollFloat_86A6A0(slotNode, 0x1E6, value);
			SetPropFloat_86A6C0(emitter, 0x1E6, factor * value);
			if (emitter)
				emitter->TriggerGlobalScript(0xDB, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			uint32_t buf[2] = {(uint32_t)(uintptr_t)slotNode, 0xFFFFFFFF};
			if (emitter)
				emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
		}
		else
		{
			if (emitter)
				emitter->TriggerGlobalScript(0xDB, nullptr);
			if (!thread->HasCallStackRef())
			{
				uint32_t buf[2] = {(uint32_t)(uintptr_t)slotNode, 0xFFFFFFFF};
				if (emitter)
					emitter->TriggerGlobalScript(0xE6, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x393
	//  (@0x4C33B0, objdump): when params+0xD4 > 0,
	//  TriggerGlobal 0x7E on params+0x58 (gated to Decrease),
	//  then TriggerGlobal 0x394 on its +0x60 word node when
	//  non-zero (gated); when params+0xBC set, TriggerGlobal
	//  0x7E on params+0x48 (gated) and 0x394 on its +0x60
	//  word (unguarded tail). Ends with Decrease.
	static void State_4C33B0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		if ((int)parameters[0xD4 / sizeof(uint32_t)] > 0)
		{
			Node* emitter = ParamNode(node, 0x58);
			if (emitter)
				emitter->TriggerGlobalScript(0x7E, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			Node* fieldNode = emitter
				? (Node*)(uintptr_t)*(const uint32_t*)((const char*)emitter + 0x60) : nullptr;
			if (fieldNode)
			{
				fieldNode->TriggerGlobalScript(0x394, nullptr);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}
		if (parameters[0xBC / sizeof(uint32_t)] != 0)
		{
			Node* emitter = ParamNode(node, 0x48);
			if (emitter)
				emitter->TriggerGlobalScript(0x7E, nullptr);
			if (!thread->HasCallStackRef())
			{
				Node* fieldNode = emitter
					? (Node*)(uintptr_t)*(const uint32_t*)((const char*)emitter + 0x60) : nullptr;
				if (fieldNode)
					fieldNode->TriggerGlobalScript(0x394, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x402
	//  (@0x4C3430, objdump): thread slots 17/18/19 from
	//  params+0xBC||+0xC0 / +0xD4>0 / +0xC4==1 (as
	//  State_4C0840); slot17 set -> TriggerGlobal 0xDB on
	//  params+0x48 (gated to Decrease); else slot19 clear
	//  and slot18 clear -> Decrease; else TriggerGlobal
	//  0xDB on params+0x58 (gated) and 0x398 on its +0x60
	//  word node when non-zero. Ends with Decrease.
	static void State_4C3430(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		const int flag17 = (parameters[0xBC / sizeof(uint32_t)] != 0 ||
		                    parameters[0xC0 / sizeof(uint32_t)] != 0) ? 1 : 0;
		thread->CurrentLocalSlot(17) = flag17;
		const int flag18 = *(const float*)&parameters[0xD4 / sizeof(uint32_t)] > 0.0f ? 1 : 0;
		thread->CurrentLocalSlot(18) = flag18;
		const int flag19 = parameters[0xC4 / sizeof(uint32_t)] == 1 ? 1 : 0;
		thread->CurrentLocalSlot(19) = flag19;

		if (flag17)
		{
			if (Node* emitter = ParamNode(node, 0x48))
				emitter->TriggerGlobalScript(0xDB, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		else if (flag19 == 0 && flag18 == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* emitter58 = ParamNode(node, 0x58);
		if (emitter58)
			emitter58->TriggerGlobalScript(0xDB, nullptr);
		if (!thread->HasCallStackRef())
		{
			Node* fieldNode = emitter58
				? (Node*)(uintptr_t)*(const uint32_t*)((const char*)emitter58 + 0x60) : nullptr;
			if (fieldNode)
				fieldNode->TriggerGlobalScript(0x398, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x68C
	//  (@0x4C26E0, objdump): when args[0] is zero, straight
	//  Decrease. Cache params[0x5B4] > 0: TriggerGlobal 0xDB
	//  on params+0x48/+0x4C/+0x50 (each gated to Decrease).
	//  Else node journal (0x3F), params+0x110 = 1, node
	//  TriggerGlobal 0x17D (args {args[0], Common
	//  params[0x84]}). Ends with DecreaseStateMessageCount.
	static void State_4C26E0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const uint32_t arg0 = args ? *(const uint32_t*)args : 0;

		if (arg0 != 0)
		{
			if ((int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] > 0)
			{
				for (int k = 0; k < 3; ++k)
				{
					if (Node* emitter = ParamNode(node, 0x48 + k * 4))
						emitter->TriggerGlobalScript(0xDB, nullptr);
					if (thread->HasCallStackRef())
						break;
				}
			}
			else
			{
				node->_86B4B0(0x3F);
				parameters[0x110 / sizeof(uint32_t)] = 1;
				uint32_t buf[2] = {arg0,
				                   CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)]};
				node->TriggerGlobalScript(0x17D, buf);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x380
	//  (@0x4C5D10, objdump): slot0 = 0; journal (0x43) and
	//  params+0x120 = (params+0x108 != 0); journals (0x2B)/
	//  (0x2A) clearing params+0xC0/+0xBC. When params+0x108
	//  is zero and Cache params[0x5B4] > 0: journal (0x42),
	//  slot0 = 1, params+0x11C = 0, StoreMethodInformation
	//  (@48CE10) pairing Handler_4C5900 -> Handler_4C42F0.
	//  Else node TriggerGlobal 0x383 (gated), and when
	//  params+0x108 zero and Cache params[0x5AC] set, node
	//  TriggerGlobal 0x2A7 (args {Cache[0x5AC]}). Ends with
	//  DecreaseStateMessageCount.
	static void State_4C5D10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;

		node->_86B4B0(0x43);
		parameters[0x120 / sizeof(uint32_t)] =
			parameters[0x108 / sizeof(uint32_t)] != 0 ? 1 : 0;
		node->_86B4B0(0x2B);
		node->_86B4B0(0x2A);
		parameters[0xC0 / sizeof(uint32_t)] = 0;
		parameters[0xBC / sizeof(uint32_t)] = 0;
		thread->CurrentLocalSlot(0) = 0;

		if (parameters[0x108 / sizeof(uint32_t)] == 0 &&
		    (int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] > 0)
		{
			node->_86B4B0(0x42);
			thread->CurrentLocalSlot(0) = 1;
			parameters[0x11C / sizeof(uint32_t)] = 0;
			thread->StoreMethodInformation(&Handler_4C5900, 0, &Handler_4C42F0, node,
			                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
			thread->DecreaseStateMessageCount();
			return;
		}

		node->TriggerGlobalScript(0x383, nullptr);
		if (!thread->HasCallStackRef() &&
		    parameters[0x108 / sizeof(uint32_t)] == 0 &&
		    CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] != 0)
		{
			uint32_t buf = CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)];
			node->TriggerGlobalScript(0x2A7, &buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x4CD
	//  (@0x4C5E40, objdump): Cache journal _86B4B0(0x14B),
	//  Cache params[0x5AC] = 0, StoreMethodInformation
	//  (@48CDF0: field_4=-1) pairing Handler_4C5900 ->
	//  Handler_4C5900 on the node with this script (native
	//  dummy [0xA3B880] = Global[55], resolved by name).
	//  Tail DecreaseStateMessageCount.
	static void State_4C5E40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		CacheScriptNode->_86B4B0(0x14B);
		CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_4C5900, -1, &Handler_4C5900, node,
		                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x1A0
	//  (@0x4C5BE0, objdump): switch on args[0]:
	//  2 -> node TriggerGlobal 0x56E (args {params+0xDC,
	//  params+0xD8}); 3 -> node TriggerGlobal 0x126 (args
	//  {params+0xE0}); 6 -> node TriggerGlobal 0x383;
	//  7 -> StoreMethodInformation (@48CE10) pairing
	//  Handler_4C5900 -> Handler_4C42F0 (dummy Global[55] by
	//  name); 8 -> Helper_4B9530; 9 -> Helper_4B96B0;
	//  11 -> node TriggerGlobal 0x380. All paths end with
	//  DecreaseStateMessageCount.
	static void State_4C5BE0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		const int selector = args ? *(const int*)args : 0;

		switch (selector)
		{
		case 2:
		{
			uint32_t buf[2] = {parameters[0xDC / sizeof(uint32_t)],
			                   parameters[0xD8 / sizeof(uint32_t)]};
			node->TriggerGlobalScript(0x56E, buf);
			break;
		}
		case 3:
		{
			uint32_t buf = parameters[0xE0 / sizeof(uint32_t)];
			node->TriggerGlobalScript(0x126, &buf);
			break;
		}
		case 6:
			node->TriggerGlobalScript(0x383, nullptr);
			break;
		case 7:
			thread->StoreMethodInformation(&Handler_4C5900, 0, &Handler_4C42F0, node,
			                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
			break;
		case 8:
			Helper_4B9530(thread, 0);
			break;
		case 9:
			Helper_4B96B0(thread, 0);
			break;
		case 11:
			node->TriggerGlobalScript(0x380, nullptr);
			break;
		default:
			break;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x430
	//  (@0x4C5E90, objdump): exits to Decrease when Cache
	//  params[0x5B8] set with params[0x5C0] clear, or Cache
	//  params[0x400] list element[0] null (journaled (0xE0)).
	//  When params+0xC4 set and Cache[0x5B8] set: clone the
	//  Cache[0x5BC] list into slot6 (Delete old slot6,
	//  journaled (0x14F) reads), clear the clone (op3),
	//  push Cache[0x5B8] node (op9; journaled (0x14F)),
	//  Cache journal (0x14E), Cache[0x5B8] = 0, then push
	//  every element of the clone-so-far?? -- native loop
	//  appends each slot6 element back via op9 (journaled
	//  (0x14F) per element, slot40 index / slot39 temp).
	//  Common tail: journal (0x42), params+0x11C = 1,
	//  StoreMethodInformation (@48CE10) pairing
	//  Handler_4C5900 -> Handler_4C42F0. Ends with Decrease.
	static void State_4C5E90(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);

		if (CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] != 0 &&
		    CacheScriptNode->m_Parameters[0x5C0 / sizeof(uint32_t)] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		CacheScriptNode->_86B4B0(0xE0);
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x400 / sizeof(uint32_t)];
			if (!RawListElemNode(storage, 0, elemSize))
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		if (parameters[0xC4 / sizeof(uint32_t)] != 0 &&
		    CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] != 0)
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			CacheScriptNode->_86B4B0(0x14F);
			uint32_t cloneWord = CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)];
			uint32_t tempWord = cloneWord;
			if (listType)
				listType->Clone((const int*)&tempWord, (int*)&tempWord);
			cloneWord = tempWord;
			EntityListDeleteWord((uint32_t&)slots[6]);
			slots[6] = (int)cloneWord;

			CacheScriptNode->_86B4B0(0x14F);
			EntityListClear(cloneWord);
			CacheScriptNode->_86B4B0(0x14F);
			{
				uint32_t valueWord = CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)];
				uint32_t word = cloneWord;
				int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&word };
				if (listType)
					listType->PerformOperation(9, pp);
			}
			CacheScriptNode->_86B4B0(0x14E);
			CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] = 0;

			slots[0xA0 / sizeof(uint32_t)] = 0;
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)slots[6];
			const int count = RawListCount(storage, elemSize);
			for (int i = 0; i < count; ++i)
			{
				const uint32_t elemWord = RawListElemWord(storage, i, elemSize);
				slots[0x9C / sizeof(uint32_t)] = (int)elemWord;
				CacheScriptNode->_86B4B0(0x14F);
				uint32_t word = cloneWord;
				int* pp[2] = { (int*)(uintptr_t)elemWord, (int*)&word };
				if (listType)
					listType->PerformOperation(9, pp);
				slots[0xA0 / sizeof(uint32_t)] = i + 1;
			}
		}

		node->_86B4B0(0x42);
		parameters[0x11C / sizeof(uint32_t)] = 1;
		thread->StoreMethodInformation(&Handler_4C5900, 0, &Handler_4C42F0, node,
		                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x126
	//  (@0x4C5370, objdump): exits to Decrease when
	//  params+0x124 set or args[0] null. HasPropertyId
	//  (Cache params[0x17C] property) on args[0] node
	//  (result unused natively, kept for fidelity). Poll
	//  params+0x58 property 0x1F2: live -> TriggerGlobal 0x67
	//  (gated), journal (0x33), params+0xE0 = args[0],
	//  SendScript -4 (buf {node,3,0.1f}) to Cache chain
	//  params[0x254]/params[0x50]. Dead: count zero-polls
	//  among params+0x50..+0x64 into slot55 (byte 0xDC);
	//  < 2 -> same SendScript -4. Else takeover: journal
	//  (0x30), params+0xD4 = 0, args[0] Set3DEnabled(0) +
	//  SetGroup(3), TriggerScript (0x4A,0xE8) on params+0x58
	//  (gated), TriggerScript (0x4D,0xDE,{node,0}) on args[0]
	//  (gated), setter 0x1E8=0 + SetParent(node) +
	//  AddScriptProperty 4=1 on params+0x58, TriggerGlobal
	//  0xE6 ({args0, Cache[0x21C]}) on it (gated), Trigger-
	//  Global 0x4F6 on args[0] (gated), journal (0x30),
	//  params+0xD4 = 1, Helper_4C38D5. Ends with Decrease.
	static void State_4C5370(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};

		if (parameters[0x124 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* argNode = args ? (Node*)(uintptr_t)*(const uint32_t*)args : nullptr;
		if (!argNode)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			int ga[2] = {0, (int)CacheScriptNode->m_Parameters[0x17C / sizeof(uint32_t)]};
			argNode->HasPropertyId(ga);
			(void)ga[0];
		}
		slots = &thread->CurrentLocalSlot(0);

		uint32_t pollWord = 0;
		PollWord_86A6A0(paramNode(0x58), 0x1F2, pollWord);
		if (pollWord == 0)
			goto COUNT_PATH;
		if (Node* emitter = paramNode(0x58))
			emitter->TriggerGlobalScript(0x67, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x33);
		parameters[0xE0 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)argNode;
		{
			Node* chain = ParamNode(CacheScriptNode, 0x254);
			Node* target = ParamNode(chain, 0x50);
			uint32_t buf[3] = {(uint32_t)(uintptr_t)node, 3,
			                   *(const uint32_t*)(const float[]){0.1f}};
			SendScript_869E60(target, -4, buf);
		}
		thread->DecreaseStateMessageCount();
		return;

	COUNT_PATH:
		slots[0xDC / sizeof(uint32_t)] = 0;
		for (int k = 0; k < 6; ++k)
		{
			PollWord_86A6A0(paramNode(0x50 + k * 4), 0x1F2, pollWord);
			if (pollWord == 0)
				slots[0xDC / sizeof(uint32_t)] += 1;
		}
		if (slots[0xDC / sizeof(uint32_t)] < 2)
		{
			Node* chain = ParamNode(CacheScriptNode, 0x254);
			Node* target = ParamNode(chain, 0x50);
			uint32_t buf[3] = {(uint32_t)(uintptr_t)node, 3,
			                   *(const uint32_t*)(const float[]){0.1f}};
			SendScript_869E60(target, -4, buf);
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x30);
		parameters[0xD4 / sizeof(uint32_t)] = 0;
		SoundSlotSet3DEnabled(argNode, false);
		SoundSlotSetGroup(argNode, 3);
		if (Node* emitter = paramNode(0x58))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 0};
			argNode->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SetPropWord_86A6C0(paramNode(0x58), 0x1E8, 0);
		if (Node* emitter = paramNode(0x58))
			emitter->SetParent(node);
		{
			uint32_t one = 1;
			Node* emitter = paramNode(0x58);
			if (emitter)
				emitter->AddScriptProperty(4, &one);
		}
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)argNode,
			                   CacheScriptNode->m_Parameters[0x21C / sizeof(uint32_t)]};
			Node* emitter = paramNode(0x58);
			if (emitter)
				emitter->TriggerGlobalScript(0xE6, buf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		argNode->TriggerGlobalScript(0x4F6, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x30);
		parameters[0xD4 / sizeof(uint32_t)] = 1;
		ScriptThread::CurrentScriptNode = node;
		Helper_4C38D5(thread, 0);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x358
	//  (@0x4C22A0, objdump): thread slot21 = 2, journal
	//  (0x44), params+0x124 = 0, TriggerGlobal 0xDB on
	//  params+0x48 (gated), TriggerGlobal 0x67 on
	//  params+0x50 (gated), journal (0x3E), params+0x10C=0.
	//  Struct-res scan (slot60 index, slot1 struct,
	//  Cache-chain list outer slot elem403*3*8 / inner
	//  Global[336], journaled (4) per element, poll 0x62D +
	//  TriggerGlobal 0x141 {1}, gated pop-free thread+0x3C
	//  checks); params+0x12C entity sweep (slot61, journaled
	//  (0x46), poll 0x62D + TriggerGlobal 0x141 {1}, gated);
	//  Cache params[0x2A8] list sweep (slot62, journaled (0)
	//  on its holder node, TriggerGlobal 0xDB per element,
	//  gated); SendScript -17 (null args) to Common
	//  params[0x84] params[0x70] node (gated); vol group 0
	//  from Cache params[0x398] prop 0xD. Ends with Decrease.
	static void State_4C22A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};

		thread->CurrentLocalSlot(0x15) = 2;
		node->_86B4B0(0x44);
		parameters[0x124 / sizeof(uint32_t)] = 0;
		if (Node* emitter = paramNode(0x48))
			emitter->TriggerGlobalScript(0xDB, nullptr);
		if (gatedOut())
			goto DECREASE;
		if (Node* emitter = paramNode(0x50))
			emitter->TriggerGlobalScript(0x67, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;
		node->_86B4B0(0x3E);
		parameters[0x10C / sizeof(uint32_t)] = 0;

		slots[0xF0 / sizeof(uint32_t)] = -1;
		GenericResDelete((uint32_t&)slots[1]);
		GenericResReturnNew((uint32_t&)slots[1]);
		{
			const int elem403 = ListElemSizeDwords(403);
			const int elem336 = ListElemSizeDwords(336);
			for (;;)
			{
				Node* chain254 = ParamNode(CacheScriptNode, 0x254);
				Node* chain40 = ParamNode(chain254, 0x40);
				uint32_t listWord = chain40 && chain40->m_Parameters
					? chain40->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
				if (chain40)
					chain40->_86B4B0(4);
				slots = &thread->CurrentLocalSlot(0);
				slots[0xF0 / sizeof(uint32_t)] += 1;
				char* outerBuf = RawListBuffer((const void*)(uintptr_t)listWord);
				const void* outerSlot = (outerBuf && elem403 > 0)
					? *(void**)(outerBuf + (size_t)elem403 * 3 * 8) : nullptr;
				const int count = RawListCount(outerSlot, elem336);
				if (slots[0xF0 / sizeof(uint32_t)] >= count)
					break;
				GenericResDelete((uint32_t&)slots[1]);
				char* innerBuf = RawListBuffer(outerSlot);
				if (innerBuf && elem336 > 0)
				{
					const uint32_t* elemWords = (const uint32_t*)(innerBuf + (size_t)elem336 * (size_t)slots[0xF0 / sizeof(uint32_t)] * 4);
					GenericResCloneWords(elemWords, (uint32_t&)slots[1]);
					uint32_t* structBuf = (uint32_t*)(uintptr_t)slots[1];
					uint32_t word0 = structBuf ? structBuf[0] : 0;
					slots[0x8 / sizeof(uint32_t)] = (int)word0;
					if (word0 != 0)
					{
						uint32_t propWord = 0;
						PollWord_86A6A0((Node*)(uintptr_t)word0, 0x62D, propWord);
						uint32_t buf = 1;
						if (Node* triggerNode = (Node*)(uintptr_t)propWord)
							triggerNode->TriggerGlobalScript(0x141, &buf);
					}
				}
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					goto DECREASE;
			}
		}

		slots[0xF4 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			node->_86B4B0(0x46);
			slots[0xF4 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)parameters[0x12C / sizeof(uint32_t)];
			const int count = RawListCount(storage, elem65);
			if (slots[0xF4 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0xF4 / sizeof(uint32_t)], elem65);
			slots[0x10 / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (!elem)
				continue;
			uint32_t propWord = 0;
			PollWord_86A6A0(elem, 0x62D, propWord);
			uint32_t buf = 1;
			if (Node* triggerNode = (Node*)(uintptr_t)propWord)
				triggerNode->TriggerGlobalScript(0x141, &buf);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		slots[0xF8 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			Node* cache2A8 = ParamNode(CacheScriptNode, 0x2A8);
			uint32_t listWord = cache2A8 && cache2A8->m_Parameters
				? cache2A8->m_Parameters[0x4 / sizeof(uint32_t)] : 0;
			if (cache2A8)
				cache2A8->_86B4B0(0);
			slots[0xF8 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)listWord;
			const int count = RawListCount(storage, elem65);
			if (slots[0xF8 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0xF8 / sizeof(uint32_t)], elem65);
			slots[0x3C / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (elem)
				elem->TriggerGlobalScript(0xDB, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* target = ParamNode(common84, 0x70);
			SendScript_869E60(target, -17, nullptr);
		}
		if (!gatedOut())
			VolGroup(ParamNode(CacheScriptNode, 0x398), 0xD, 0, 1.0f);

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x350
	//  (@0x4C1D80, objdump): Cache params[0x2A8] list sweep
	//  (slot58 index, journaled (0) on the holder node,
	//  TriggerGlobal 0x67 per element into slot15, gated);
	//  slot59 = (Cache params[0x25C] params[0x5C] == 2 &&
	//  params+0xC0 == 1); op3-clear slot10 list(entity);
	//  slot59 set -> op9 push params+0x48 +0x60 word onto
	//  slot10, else TriggerGlobal 0x67 + TriggerScript
	//  (0x4A,0xE8) on params+0x48 (gated); TriggerGlobal
	//  0x67 seq then TriggerScript (0x4A,0xE8) seq on
	//  params+0x4C..+0x64 (gated); Cache journal (0x150),
	//  Cache params[0x5C0] = 1, Cache journal (0xD6),
	//  TriggerScript (0x50,0xE1,{slot10, Cache[0x3D8] elem
	//  [71]}) on elem71 node (gated); Stop/Deallocate
	//  global streamed sound (tBuiltin); journal (0x44),
	//  params+0x124 = 1; slot59 set -> Decrease; Cache
	//  journal (0xF4); FindNode "StartMissionMusic" on
	//  Cache params[0x450] list element [Cache[0x25C]
	//  params[0x5C]] into slot42 (gated, null -> Decrease);
	//  TriggerScript (0x4D,0xDE,{node,0}) on it (gated);
	//  SetGroup(2) on slot42, AddScriptProperty 4=1 +
	//  TriggerGlobal 0xE6 ({slot42, Cache[0x220]}) on
	//  params+0x50 (gated); journal (0x3E), params+0x10C=1.
	//  Ends with DecreaseStateMessageCount.
	static void State_4C1D80(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};

		slots[0xE8 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			Node* cache2A8 = ParamNode(CacheScriptNode, 0x2A8);
			uint32_t listWord = cache2A8 && cache2A8->m_Parameters
				? cache2A8->m_Parameters[0x4 / sizeof(uint32_t)] : 0;
			if (cache2A8)
				cache2A8->_86B4B0(0);
			slots = &thread->CurrentLocalSlot(0);
			slots[0xE8 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)listWord;
			const int count = RawListCount(storage, elem65);
			if (slots[0xE8 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0xE8 / sizeof(uint32_t)], elem65);
			slots[0x3C / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (elem)
				elem->TriggerGlobalScript(0x67, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		int flag59 = 0;
		{
			Node* cache25C = ParamNode(CacheScriptNode, 0x25C);
			const int sceneField = cache25C && cache25C->m_Parameters
				? (int)cache25C->m_Parameters[0x5C / sizeof(uint32_t)] : 0;
			if (sceneField == 2 &&
			    (int)parameters[0xC0 / sizeof(uint32_t)] == 1)
				flag59 = 1;
		}
		slots[0xEC / sizeof(uint32_t)] = flag59;
		EntityListClear((uint32_t)slots[0x28 / sizeof(uint32_t)]);

		if (flag59)
		{
			Node* emitter48 = paramNode(0x48);
			const uint32_t fieldWord = emitter48
				? *(const uint32_t*)((const char*)emitter48 + 0x60) : 0;
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			uint32_t listWord = (uint32_t)slots[0x28 / sizeof(uint32_t)];
			int* pp[2] = { (int*)(uintptr_t)fieldWord, (int*)&listWord };
			if (listType)
				listType->PerformOperation(9, pp);
		}
		else
		{
			if (Node* emitter = paramNode(0x48))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (gatedOut())
				goto DECREASE;
			if (Node* emitter = paramNode(0x48))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;
		}

		for (int k = 0; k < 7; ++k)
		{
			if (Node* emitter = paramNode(0x4C + k * 4))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (gatedOut())
				goto DECREASE;
		}
		for (int k = 0; k < 7; ++k)
		{
			if (Node* emitter = paramNode(0x4C + k * 4))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;
		}

		CacheScriptNode->_86B4B0(0x150);
		CacheScriptNode->m_Parameters[0x5C0 / sizeof(uint32_t)] = 1;
		CacheScriptNode->_86B4B0(0xD6);
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x3D8 / sizeof(uint32_t)];
			Node* elem71 = RawListElemNode(storage, 71, elemSize);
			//  Native args buffer is {slot10 word} only
			//  (word1 never stored -- zeroed port-side).
			uint32_t buf[2] = {(uint32_t)slots[0x28 / sizeof(uint32_t)], 0};
			if (elem71)
				elem71->TriggerScript(0x50, 0xE1, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;
		{
			int buf[1] = {0};
			if (tBuiltin)
				tBuiltin->StopGlobalStreamedSound(buf);
			if (tBuiltin)
				tBuiltin->DeallocateGlobalStreamedSound(nullptr);
		}
		node->_86B4B0(0x44);
		parameters[0x124 / sizeof(uint32_t)] = 1;
		if (slots[0xEC / sizeof(uint32_t)] != 0)
			goto DECREASE;

		CacheScriptNode->_86B4B0(0xF4);
		{
			Node* cache25C = ParamNode(CacheScriptNode, 0x25C);
			const int index = cache25C && cache25C->m_Parameters
				? (int)cache25C->m_Parameters[0x5C / sizeof(uint32_t)] : 0;
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x450 / sizeof(uint32_t)];
			Node* context = RawListElemNode(storage, index, elemSize);
			Node* found = nullptr;
			if (context)
			{
				int findArgs[2] = {0, (int)"StartMissionMusic"};
				context->FindNode_Impl(findArgs);
				found = (Node*)(uintptr_t)(uint32_t)findArgs[0];
			}
			slots[0xA8 / sizeof(uint32_t)] = (int)(uintptr_t)found;
			if (gatedOut() || !found)
				goto DECREASE;
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 0};
			found->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;
		SoundSlotSetGroup((Node*)(uintptr_t)slots[0xA8 / sizeof(uint32_t)], 2);
		{
			uint32_t one = 1;
			Node* emitter = paramNode(0x50);
			if (emitter)
				emitter->AddScriptProperty(4, &one);
		}
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)slots[0xA8 / sizeof(uint32_t)],
			                   CacheScriptNode->m_Parameters[0x220 / sizeof(uint32_t)]};
			Node* emitter = paramNode(0x50);
			if (emitter)
				emitter->TriggerGlobalScript(0xE6, buf);
		}
		if (gatedOut())
			goto DECREASE;
		node->_86B4B0(0x3E);
		parameters[0x10C / sizeof(uint32_t)] = 1;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x171
	//  (@0x4C27E0, objdump): journal (0x3D), params+0x108 = 1.
	//  When params+0xC0 is zero, emitter params+0x48:
	//  TriggerGlobal 0x7E (gated), then 0x394 on its +0x60
	//  word node when non-zero (gated). Emitters
	//  params+0x4C..+0x64: same 0x7E/0x394 pair (gated);
	//  params+0x70/+0x74: TriggerGlobal 0x7E (gated).
	//  Three sweeps: struct-res scan (slot63, Cache-chain
	//  outer slot, journaled (4), poll 0x62D + TriggerGlobal
	//  0x140 zero-args, gated); params+0x12C entity sweep
	//  (slot64, journaled (0x46), poll 0x62D + TriggerGlobal
	//  0x140, gated); Cache params[0x2A8] list sweep (slot65,
	//  journaled (0), TriggerGlobal 0x7E per element,
	//  gated). Tail: SendScript -16 (zero args) to Common
	//  params[0x84] params[0x70] node. Ends with Decrease.
	static void State_4C27E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};

		node->_86B4B0(0x3D);
		parameters[0x108 / sizeof(uint32_t)] = 1;
		if (parameters[0xC0 / sizeof(uint32_t)] == 0)
		{
			Node* emitter = paramNode(0x48);
			if (emitter)
				emitter->TriggerGlobalScript(0x7E, nullptr);
			if (gatedOut())
				goto DECREASE;
			Node* fieldNode = emitter
				? (Node*)(uintptr_t)*(const uint32_t*)((const char*)emitter + 0x60) : nullptr;
			if (fieldNode)
			{
				fieldNode->TriggerGlobalScript(0x394, nullptr);
				if (gatedOut())
					goto DECREASE;
			}
		}
		for (int k = 0; k < 7; ++k)
		{
			Node* emitter = paramNode(0x4C + k * 4);
			if (emitter)
				emitter->TriggerGlobalScript(0x7E, nullptr);
			if (gatedOut())
				goto DECREASE;
			Node* fieldNode = emitter
				? (Node*)(uintptr_t)*(const uint32_t*)((const char*)emitter + 0x60) : nullptr;
			if (fieldNode)
			{
				fieldNode->TriggerGlobalScript(0x394, nullptr);
				if (gatedOut())
					goto DECREASE;
			}
		}
		if (Node* emitter = paramNode(0x70))
			emitter->TriggerGlobalScript(0x7E, nullptr);
		if (gatedOut())
			goto DECREASE;
		if (Node* emitter = paramNode(0x74))
			emitter->TriggerGlobalScript(0x7E, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;

		slots[0xFC / sizeof(uint32_t)] = -1;
		GenericResDelete((uint32_t&)slots[1]);
		GenericResReturnNew((uint32_t&)slots[1]);
		{
			const int elem403 = ListElemSizeDwords(403);
			const int elem336 = ListElemSizeDwords(336);
			for (;;)
			{
				Node* chain254 = ParamNode(CacheScriptNode, 0x254);
				Node* chain40 = ParamNode(chain254, 0x40);
				uint32_t listWord = chain40 && chain40->m_Parameters
					? chain40->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
				if (chain40)
					chain40->_86B4B0(4);
				slots = &thread->CurrentLocalSlot(0);
				slots[0xFC / sizeof(uint32_t)] += 1;
				char* outerBuf = RawListBuffer((const void*)(uintptr_t)listWord);
				const void* outerSlot = (outerBuf && elem403 > 0)
					? *(void**)(outerBuf + (size_t)elem403 * 3 * 8) : nullptr;
				const int count = RawListCount(outerSlot, elem336);
				if (slots[0xFC / sizeof(uint32_t)] >= count)
					break;
				GenericResDelete((uint32_t&)slots[1]);
				char* innerBuf = RawListBuffer(outerSlot);
				if (innerBuf && elem336 > 0)
				{
					const uint32_t* elemWords = (const uint32_t*)(innerBuf + (size_t)elem336 * (size_t)slots[0xFC / sizeof(uint32_t)] * 4);
					GenericResCloneWords(elemWords, (uint32_t&)slots[1]);
					uint32_t* structBuf = (uint32_t*)(uintptr_t)slots[1];
					uint32_t word0 = structBuf ? structBuf[0] : 0;
					slots[0x8 / sizeof(uint32_t)] = (int)word0;
					if (word0 != 0)
					{
						uint32_t propWord = 0;
						PollWord_86A6A0((Node*)(uintptr_t)word0, 0x62D, propWord);
						if (Node* triggerNode = (Node*)(uintptr_t)propWord)
							triggerNode->TriggerGlobalScript(0x140, nullptr);
					}
				}
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					goto DECREASE;
			}
		}

		slots[0x100 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			node->_86B4B0(0x46);
			slots[0x100 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)parameters[0x12C / sizeof(uint32_t)];
			const int count = RawListCount(storage, elem65);
			if (slots[0x100 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x100 / sizeof(uint32_t)], elem65);
			slots[0x10 / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (!elem)
				continue;
			uint32_t propWord = 0;
			PollWord_86A6A0(elem, 0x62D, propWord);
			if (Node* triggerNode = (Node*)(uintptr_t)propWord)
				triggerNode->TriggerGlobalScript(0x140, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		slots[0x104 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			Node* cache2A8 = ParamNode(CacheScriptNode, 0x2A8);
			uint32_t listWord = cache2A8 && cache2A8->m_Parameters
				? cache2A8->m_Parameters[0x4 / sizeof(uint32_t)] : 0;
			if (cache2A8)
				cache2A8->_86B4B0(0);
			slots[0x104 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)listWord;
			const int count = RawListCount(storage, elem65);
			if (slots[0x104 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x104 / sizeof(uint32_t)], elem65);
			slots[0x3C / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (elem)
				elem->TriggerGlobalScript(0x7E, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* target = ParamNode(common84, 0x70);
			SendScript_869E60(target, -16, nullptr);
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x383
	//  (@0x4C0C20, objdump): exits to Decrease when
	//  params+0x124 set or Cache params[0x5B4] set. Cache
	//  journal (0x14E), Cache params[0x5B8] = 0. Poll
	//  params+0x48 0x1F2 live: TriggerGlobal 0x67 on
	//  params+0x48 (gated) then +0x4C, Decrease. Dead:
	//  journal (0x2C), params+0xC4 = 0, Cache journal
	//  (0x14F), Cache[0x5BC] list count <= 0 -> Decrease;
	//  poll params+0x4C live: journal (0x2C), params+0xC4
	//  = 0, TriggerGlobal 0x67 on +0x4C (gated), SendScript
	//  -4 (buf {node,6,0.1f}) to Cache-chain target, Decrease.
	//  Dead: TriggerScript (0x4A,0xE8) on +0x48/+0x4C
	//  (gated), Cache journal (0x14F), Cache[0x5B8] =
	//  element[0] of Cache[0x5BC] list (journaled (0x14E),
	//  zero -> Decrease); journal (0x14F), op4-erase
	//  index 0 from Cache[0x5BC] list; params+0xBC set ->
	//  Decrease; Cache[0x5B8] Set3DEnabled(0) + SetGroup(2),
	//  copy 0xE2 and 0x1E2 to params+0x48, journal (0x2C),
	//  params+0xC4 = 1, TriggerScript (0x4D,0xDE,{node,1})
	//  on Cache[0x5B8] (gated), setter 0x1E8=0; params+0xF4
	//  set: TriggerGlobal 0x4A8 on params+0xF4 node (gated),
	//  journal (0x38), params+0xF4 = 0. AddScriptProperty
	//  4=1 + TriggerScript (0x49,0xE7,{Cache[0x5B8],
	//  Cache[0x230]}) on params+0x48. Ends with Decrease.
	static void State_4C0C20(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* cache5B8 = nullptr;
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};

		if (parameters[0x124 / sizeof(uint32_t)] != 0)
			goto DECREASE;
		if (CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] != 0)
			goto DECREASE;
		CacheScriptNode->_86B4B0(0x14E);
		CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] = 0;

		{
			uint32_t pollWord = 0;
			PollWord_86A6A0(paramNode(0x48), 0x1F2, pollWord);
			if (pollWord != 0)
			{
				if (Node* emitter = paramNode(0x48))
					emitter->TriggerGlobalScript(0x67, nullptr);
				if (gatedOut())
					goto DECREASE;
				if (Node* emitter = paramNode(0x4C))
					emitter->TriggerGlobalScript(0x67, nullptr);
				goto DECREASE;
			}
		}

		node->_86B4B0(0x2C);
		parameters[0xC4 / sizeof(uint32_t)] = 0;
		CacheScriptNode->_86B4B0(0x14F);
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)];
			if (RawListCount(storage, elemSize) <= 0)
				goto DECREASE;
		}

		{
			uint32_t pollWord = 0;
			PollWord_86A6A0(paramNode(0x4C), 0x1F2, pollWord);
			if (pollWord != 0)
			{
				node->_86B4B0(0x2C);
				parameters[0xC4 / sizeof(uint32_t)] = 0;
				if (Node* emitter = paramNode(0x4C))
					emitter->TriggerGlobalScript(0x67, nullptr);
				if (gatedOut())
					goto DECREASE;
				Node* chain = ParamNode(CacheScriptNode, 0x254);
				Node* target = ParamNode(chain, 0x50);
				uint32_t buf[3] = {(uint32_t)(uintptr_t)node, 6,
				                   *(const uint32_t*)(const float[]){0.1f}};
				SendScript_869E60(target, -4, buf);
				goto DECREASE;
			}
		}

		if (Node* emitter = paramNode(0x48))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		if (gatedOut())
			goto DECREASE;
		if (Node* emitter = paramNode(0x4C))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		if (gatedOut())
			goto DECREASE;

		CacheScriptNode->_86B4B0(0x14F);
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)];
			Node* elem0 = RawListElemNode(storage, 0, elemSize);
			CacheScriptNode->_86B4B0(0x14E);
			CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)elem0;
		}
		if (CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] == 0)
			goto DECREASE;

		CacheScriptNode->_86B4B0(0x14F);
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			uint32_t listWord = CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)];
			int idx = 0;
			int* pp[2] = { &idx, (int*)&listWord };
			if (listType)
				listType->PerformOperation(4, pp);
		}
		if (parameters[0xBC / sizeof(uint32_t)] != 0)
			goto DECREASE;

		cache5B8 = ParamNode(CacheScriptNode, 0x5B8);
		SoundSlotSet3DEnabled(cache5B8, false);
		SoundSlotSetGroup(cache5B8, 2);
		{
			uint32_t propWord = 0;
			PollWord_86A6A0(cache5B8, 0xE2, propWord);
			SetProp_86A6C0(paramNode(0x48), 0xE2, &propWord);
		}
		node->_86B4B0(0x2C);
		parameters[0xC4 / sizeof(uint32_t)] = 1;
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 1};
			if (cache5B8)
				cache5B8->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		if (gatedOut())
			goto DECREASE;
		SetPropWord_86A6C0(paramNode(0x48), 0x1E8, 0);
		{
			float value = 0.0f;
			PollFloat_86A6A0(cache5B8, 0x1E2, value);
			SetPropFloat_86A6C0(paramNode(0x48), 0x1E2, value);
		}
		if (parameters[0xF4 / sizeof(uint32_t)] != 0)
		{
			Node* f4Node = paramNode(0xF4);
			if (f4Node)
				f4Node->TriggerGlobalScript(0x4A8, nullptr);
			if (gatedOut())
				goto DECREASE;
			node->_86B4B0(0x38);
			parameters[0xF4 / sizeof(uint32_t)] = 0;
		}
		{
			uint32_t one = 1;
			Node* emitter = paramNode(0x48);
			if (emitter)
				emitter->AddScriptProperty(4, &one);
		}
		{
			uint32_t buf[2] = {CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)],
			                   CacheScriptNode->m_Parameters[0x230 / sizeof(uint32_t)]};
			Node* emitter = paramNode(0x48);
			if (emitter)
				emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x23B
	//  (@0x4C0FD0, objdump): slot56 (byte 0xE0) = 1; when
	//  args[0] set, HasPropertyId(args0, Cache params[0x17C])
	//  -- zero result clears slot56; slot56 zero -> Decrease.
	//  Journal (0x38), params+0xF4 = args[1]. When Cache
	//  params[0x5B4] > 0 or params+0xC0 == 1: args[1] zero ->
	//  journaled Cache (0x14F) op3-clear of Cache[0x5BC] list;
	//  args[0] zero -> Decrease; else journaled (0x14F) op9
	//  push args[0] onto Cache[0x5BC], Decrease. Else:
	//  journal (0x2C), slot57 (byte 0xE4) = 0, params+0xC4=1;
	//  args[0] zero -> TriggerGlobal 0x67 on params+0x48
	//  (gated) to common; args[1] zero -> slot57=1 to common;
	//  poll params+0x48 == 1 with Cache[0x5B8] set ->
	//  journaled (0x14F) op9 push args[0] onto Cache[0x5BC]
	//  to common; else poll params+0x4C: nonzero ->
	//  TriggerGlobal 0x67 + TriggerScript (0x4A,0xE8) on it
	//  (gated), then slot57=1 to common. Common: slot57
	//  zero -> Decrease; TriggerGlobal 0xDB on
	//  params+0x48/+0x4C (gated); Cache journal (0x14E),
	//  Cache[0x5B8] = args[0]. Polls of +0x48/+0x4C 0x1F2:
	//  either live -> re-poll +0x48 (buf init 1): zero ->
	//  journaled (0x14F) op3-clear + op9-push args[0] onto
	//  Cache[0x5BC], TriggerGlobal 0x67 on +0x4C (gated),
	//  SendScript -4 {node,6,0.1f} to Cache-chain target;
	//  nonzero -> journaled (0x14F) op3-clear + op9-push,
	//  TriggerGlobal 0x67 on +0x4C/+0x48 (gated). Both dead:
	//  TriggerScript (0x4A,0xE8) on +0x48/+0x4C (gated),
	//  Cache journal (0x14E), Cache[0x5B8] = args[0],
	//  Set3DEnabled(0)/SetGroup(2) on it, copy 0xE2 to
	//  +0x48, setter 0x1E8=0, TriggerScript (0x4D,0xDE,
	//  {node,1}) on it (gated), copy 0x1E2, AddScriptProperty
	//  4=1, TriggerScript (0x49,0xE7,{Cache[0x5B8],
	//  Cache[0x230]}) on +0x48 (gated), TriggerGlobal 0x4F6
	//  on Cache[0x5B8] when set (gated), TriggerGlobal 0x4A8
	//  on params+0xF4 node (gated), journal (0x38),
	//  params+0xF4 = 0. Ends with DecreaseStateMessageCount.
	static void State_4C0FD0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		Node* cache5B8 = nullptr;
		int* slots = &thread->CurrentLocalSlot(0);
		const uint32_t* words = (const uint32_t*)args;
		const uint32_t arg0 = words ? words[0] : 0;
		const uint32_t arg1 = words ? words[1] : 0;
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};
		Node* argNode = (Node*)(uintptr_t)arg0;

		slots[0xE0 / sizeof(uint32_t)] = 1;
		if (arg0 != 0)
		{
			int ga[2] = {0, (int)CacheScriptNode->m_Parameters[0x17C / sizeof(uint32_t)]};
			argNode->HasPropertyId(ga);
			slots = &thread->CurrentLocalSlot(0);
			if (ga[0] == 0)
				slots[0xE0 / sizeof(uint32_t)] = 0;
		}
		if (slots[0xE0 / sizeof(uint32_t)] == 0)
			goto DECREASE;
		node->_86B4B0(0x38);
		parameters[0xF4 / sizeof(uint32_t)] = arg1;

		if ((int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] > 0 ||
		    (int)parameters[0xC0 / sizeof(uint32_t)] == 1)
		{
			if (arg1 == 0)
			{
				CacheScriptNode->_86B4B0(0x14F);
				EntityListClear(CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)]);
			}
			if (arg0 == 0)
				goto DECREASE;
			CacheScriptNode->_86B4B0(0x14F);
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[65];
				uint32_t listWord = CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)];
				int* pp[2] = { (int*)(uintptr_t)arg0, (int*)&listWord };
				if (listType)
					listType->PerformOperation(9, pp);
			}
			goto DECREASE;
		}

		node->_86B4B0(0x2C);
		slots[0xE4 / sizeof(uint32_t)] = 0;
		parameters[0xC4 / sizeof(uint32_t)] = 1;
		if (arg0 == 0)
		{
			if (Node* emitter = paramNode(0x48))
				emitter->TriggerGlobalScript(0x67, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}
		else if (arg1 == 0)
		{
			slots[0xE4 / sizeof(uint32_t)] = 1;
		}
		else
		{
			uint32_t pollWord = 0;
			PollWord_86A6A0(paramNode(0x48), 0x1F2, pollWord);
			bool pushed = false;
			if (pollWord == 1 &&
			    CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] != 0)
			{
				CacheScriptNode->_86B4B0(0x14F);
				DataType* const listType = (DataType*)GlobalScriptsArray[65];
				uint32_t listWord = CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)];
				int* pp[2] = { (int*)(uintptr_t)arg0, (int*)&listWord };
				if (listType)
					listType->PerformOperation(9, pp);
				pushed = true;
			}
			if (!pushed)
			{
				PollWord_86A6A0(paramNode(0x4C), 0x1F2, pollWord);
				if (pollWord != 0)
				{
					if (Node* emitter = paramNode(0x4C))
						emitter->TriggerGlobalScript(0x67, nullptr);
					if (gatedOut())
						goto DECREASE;
					if (Node* emitter = paramNode(0x4C))
						emitter->TriggerScript(0x4A, 0xE8, nullptr);
					slots = &thread->CurrentLocalSlot(0);
					if (gatedOut())
						goto DECREASE;
				}
				slots[0xE4 / sizeof(uint32_t)] = 1;
			}
		}

		if (slots[0xE4 / sizeof(uint32_t)] == 0)
			goto DECREASE;
		if (Node* emitter = paramNode(0x48))
			emitter->TriggerGlobalScript(0xDB, nullptr);
		if (gatedOut())
			goto DECREASE;
		if (Node* emitter = paramNode(0x4C))
			emitter->TriggerGlobalScript(0xDB, nullptr);
		if (gatedOut())
			goto DECREASE;

		CacheScriptNode->_86B4B0(0x14E);
		CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] = arg0;
		{
			uint32_t poll48 = 0, poll4C = 0;
			PollWord_86A6A0(paramNode(0x48), 0x1F2, poll48);
			if (poll48 == 0)
				PollWord_86A6A0(paramNode(0x4C), 0x1F2, poll4C);
			if (poll48 != 0 || poll4C != 0)
			{
				uint32_t repoll = 1;
				PollWord_86A6A0(paramNode(0x48), 0x1F2, repoll);
				if (repoll == 0)
				{
					CacheScriptNode->_86B4B0(0x14F);
					EntityListClear(CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)]);
					CacheScriptNode->_86B4B0(0x14F);
					DataType* const listType = (DataType*)GlobalScriptsArray[65];
					uint32_t listWord = CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)];
					int* pp[2] = { (int*)(uintptr_t)arg0, (int*)&listWord };
					if (listType)
						listType->PerformOperation(9, pp);
					if (Node* emitter = paramNode(0x4C))
						emitter->TriggerGlobalScript(0x67, nullptr);
					if (gatedOut())
						goto DECREASE;
					Node* chain = ParamNode(CacheScriptNode, 0x254);
					Node* target = ParamNode(chain, 0x50);
					uint32_t buf[3] = {(uint32_t)(uintptr_t)node, 6,
					                   *(const uint32_t*)(const float[]){0.1f}};
					SendScript_869E60(target, -4, buf);
					goto DECREASE;
				}
				CacheScriptNode->_86B4B0(0x14F);
				EntityListClear(CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)]);
				CacheScriptNode->_86B4B0(0x14F);
				{
					DataType* const listType = (DataType*)GlobalScriptsArray[65];
					uint32_t listWord = CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)];
					int* pp[2] = { (int*)(uintptr_t)arg0, (int*)&listWord };
					if (listType)
						listType->PerformOperation(9, pp);
				}
				if (Node* emitter = paramNode(0x4C))
					emitter->TriggerGlobalScript(0x67, nullptr);
				if (gatedOut())
					goto DECREASE;
				if (Node* emitter = paramNode(0x48))
					emitter->TriggerGlobalScript(0x67, nullptr);
				goto DECREASE;
			}
		}

		if (Node* emitter = paramNode(0x48))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		if (gatedOut())
			goto DECREASE;
		if (Node* emitter = paramNode(0x4C))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		if (gatedOut())
			goto DECREASE;

		CacheScriptNode->_86B4B0(0x14E);
		CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] = arg0;
		cache5B8 = ParamNode(CacheScriptNode, 0x5B8);
		SoundSlotSet3DEnabled(cache5B8, false);
		SoundSlotSetGroup(cache5B8, 2);
		{
			uint32_t propWord = 0;
			PollWord_86A6A0(cache5B8, 0xE2, propWord);
			SetProp_86A6C0(paramNode(0x48), 0xE2, &propWord);
		}
		SetPropWord_86A6C0(paramNode(0x48), 0x1E8, 0);
		{
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 1};
			if (cache5B8)
				cache5B8->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}
		if (gatedOut())
			goto DECREASE;
		{
			float value = 0.0f;
			PollFloat_86A6A0(cache5B8, 0x1E2, value);
			SetPropFloat_86A6C0(paramNode(0x48), 0x1E2, value);
		}
		{
			uint32_t one = 1;
			Node* emitter = paramNode(0x48);
			if (emitter)
				emitter->AddScriptProperty(4, &one);
		}
		{
			uint32_t buf[2] = {CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)],
			                   CacheScriptNode->m_Parameters[0x230 / sizeof(uint32_t)]};
			Node* emitter = paramNode(0x48);
			if (emitter)
				emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf);
		}
		if (gatedOut())
			goto DECREASE;
		if (cache5B8)
		{
			cache5B8->TriggerGlobalScript(0x4F6, nullptr);
			if (gatedOut())
				goto DECREASE;
		}
		if (parameters[0xF4 / sizeof(uint32_t)] == 0)
			goto DECREASE;
		if (Node* f4Node = paramNode(0xF4))
			f4Node->TriggerGlobalScript(0x4A8, nullptr);
		if (gatedOut())
			goto DECREASE;
		node->_86B4B0(0x38);
		parameters[0xF4 / sizeof(uint32_t)] = 0;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x3D1
	//  (@0x4C2E50, objdump): slot66 (byte 0x108) = 1, cleared
	//  when params+0xC4 set. TriggerGlobal 0x7E on
	//  params+0x70/+0x74/+0x58 (gated), 0x394 on params+0x58
	//  +0x60 word when non-zero (gated), TriggerGlobal 0x7E
	//  on params+0x5C (gated). When Cache params[0x5B4] zero
	//  and slot66 set: TriggerGlobal 0x7E on params+0x48
	//  (gated) + 0x394 on its +0x60 word (gated). Then
	//  TriggerGlobal 0x7E/0x394 pairs on params+0x4C/+0x50/
	//  +0x54 (gated). Struct-res scan (slot67, Cache-chain,
	//  journaled (4), poll 0x62D + TriggerGlobal 0x140,
	//  gated); params+0x12C entity sweep (slot68, journaled
	//  (0x46), poll 0x62D + TriggerGlobal 0x140, gated);
	//  Cache params[0x2A8] sweep (slot69, journaled (0),
	//  TriggerGlobal 0x7E, gated); SendScript -16 (zero
	//  args) to Common params[0x84] params[0x70]. Ends with
	//  DecreaseStateMessageCount.
	static void State_4C2E50(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};
		auto trigger7E394 = [&](Node* emitter) -> bool
		{
			if (emitter)
				emitter->TriggerGlobalScript(0x7E, nullptr);
			if (gatedOut())
				return true;
			Node* fieldNode = emitter
				? (Node*)(uintptr_t)*(const uint32_t*)((const char*)emitter + 0x60) : nullptr;
			if (fieldNode)
			{
				fieldNode->TriggerGlobalScript(0x394, nullptr);
				if (gatedOut())
					return true;
			}
			return false;
		};

		slots[0x108 / sizeof(uint32_t)] = 1;
		if (parameters[0xC4 / sizeof(uint32_t)] != 0)
			slots[0x108 / sizeof(uint32_t)] = 0;

		if (Node* emitter = paramNode(0x70))
			emitter->TriggerGlobalScript(0x7E, nullptr);
		if (gatedOut())
			goto DECREASE;
		if (Node* emitter = paramNode(0x74))
			emitter->TriggerGlobalScript(0x7E, nullptr);
		if (gatedOut())
			goto DECREASE;
		if (trigger7E394(paramNode(0x58)))
			goto DECREASE;
		if (Node* emitter = paramNode(0x5C))
			emitter->TriggerGlobalScript(0x7E, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;

		if (CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] == 0 &&
		    slots[0x108 / sizeof(uint32_t)] != 0)
		{
			if (trigger7E394(paramNode(0x48)))
				goto DECREASE;
		}
		if (trigger7E394(paramNode(0x4C)))
			goto DECREASE;
		if (trigger7E394(paramNode(0x50)))
			goto DECREASE;
		if (trigger7E394(paramNode(0x54)))
			goto DECREASE;

		slots[0x10C / sizeof(uint32_t)] = -1;
		GenericResDelete((uint32_t&)slots[1]);
		GenericResReturnNew((uint32_t&)slots[1]);
		{
			const int elem403 = ListElemSizeDwords(403);
			const int elem336 = ListElemSizeDwords(336);
			for (;;)
			{
				Node* chain254 = ParamNode(CacheScriptNode, 0x254);
				Node* chain40 = ParamNode(chain254, 0x40);
				uint32_t listWord = chain40 && chain40->m_Parameters
					? chain40->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
				if (chain40)
					chain40->_86B4B0(4);
				slots = &thread->CurrentLocalSlot(0);
				slots[0x10C / sizeof(uint32_t)] += 1;
				char* outerBuf = RawListBuffer((const void*)(uintptr_t)listWord);
				const void* outerSlot = (outerBuf && elem403 > 0)
					? *(void**)(outerBuf + (size_t)elem403 * 3 * 8) : nullptr;
				const int count = RawListCount(outerSlot, elem336);
				if (slots[0x10C / sizeof(uint32_t)] >= count)
					break;
				GenericResDelete((uint32_t&)slots[1]);
				char* innerBuf = RawListBuffer(outerSlot);
				if (innerBuf && elem336 > 0)
				{
					const uint32_t* elemWords = (const uint32_t*)(innerBuf + (size_t)elem336 * (size_t)slots[0x10C / sizeof(uint32_t)] * 4);
					GenericResCloneWords(elemWords, (uint32_t&)slots[1]);
					uint32_t* structBuf = (uint32_t*)(uintptr_t)slots[1];
					uint32_t word0 = structBuf ? structBuf[0] : 0;
					slots[0x8 / sizeof(uint32_t)] = (int)word0;
					if (word0 != 0)
					{
						uint32_t propWord = 0;
						PollWord_86A6A0((Node*)(uintptr_t)word0, 0x62D, propWord);
						if (Node* triggerNode = (Node*)(uintptr_t)propWord)
							triggerNode->TriggerGlobalScript(0x140, nullptr);
					}
				}
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					goto DECREASE;
			}
		}

		slots[0x110 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			node->_86B4B0(0x46);
			slots[0x110 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)parameters[0x12C / sizeof(uint32_t)];
			const int count = RawListCount(storage, elem65);
			if (slots[0x110 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x110 / sizeof(uint32_t)], elem65);
			slots[0x10 / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (!elem)
				continue;
			uint32_t propWord = 0;
			PollWord_86A6A0(elem, 0x62D, propWord);
			if (Node* triggerNode = (Node*)(uintptr_t)propWord)
				triggerNode->TriggerGlobalScript(0x140, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		slots[0x114 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			Node* cache2A8 = ParamNode(CacheScriptNode, 0x2A8);
			uint32_t listWord = cache2A8 && cache2A8->m_Parameters
				? cache2A8->m_Parameters[0x4 / sizeof(uint32_t)] : 0;
			if (cache2A8)
				cache2A8->_86B4B0(0);
			slots[0x114 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)listWord;
			const int count = RawListCount(storage, elem65);
			if (slots[0x114 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x114 / sizeof(uint32_t)], elem65);
			slots[0x3C / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (elem)
				elem->TriggerGlobalScript(0x7E, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* target = ParamNode(common84, 0x70);
			SendScript_869E60(target, -16, nullptr);
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x5EE
	//  (@0x4BF980, objdump): polls args[0] node properties
	//  0x372 then 0x285 (second on the first poll result);
	//  slot43 (byte 0xAC) = mode word. Mode groups pick a
	//  Cache list (0/1/0x1B -> +0x498 journal 0x106;
	//  2/3 -> +0x48C journal 0x103; 5/0x18/0xF -> +0x4A4
	//  journal 0x109; 9/0x1E -> +0x4B0 journal 0x10C;
	//  0x16 -> +0x4BC journal 0x10F): each gated on
	//  Cache[0x274] params[4] - params+0xEC > 0x9C4, reads
	//  count into slot44 (0xB0), Rand_integer into slot45
	//  (0xB4) (negative -> tail), journals again, then via
	//  the SecuROM thunk @0x12AE874 continuation triggers
	//  0x17D on the node (args {0, elem[rand], args[0]};
	//  word0 never stored natively -- zeroed port-side).
	//  Tail (all paths): journal (0x36), params+0xEC =
	//  Cache[0x274] params[4] time word flow (mode word or
	//  rand result as spilled). Ends with Decrease.
	static void State_4BF980(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		const uint32_t arg0 = args ? *(const uint32_t*)args : 0;
		Node* argNode = (Node*)(uintptr_t)arg0;

		uint32_t poll372 = 0;
		PollWord_86A6A0(argNode, 0x372, poll372);
		uint32_t mode = 0;
		PollWord_86A6A0((Node*)(uintptr_t)poll372, 0x285, mode);
		slots[0xAC / sizeof(uint32_t)] = (int)mode;
		uint32_t timeWord = mode;

		auto pickFromList = [&](int cacheOffset, int journalId) -> bool
		{
			Node* cache274 = ParamNode(CacheScriptNode, 0x274);
			const int delta = (cache274 && cache274->m_Parameters)
				? (int)cache274->m_Parameters[0x4 / sizeof(uint32_t)] -
				      (int)parameters[0xEC / sizeof(uint32_t)] : 0;
			if (delta <= 0x9C4)
				return false;
			CacheScriptNode->_86B4B0((uint32_t)journalId);
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[cacheOffset / sizeof(uint32_t)];
			const int count = RawListCount(storage, elemSize);
			slots[0xB0 / sizeof(uint32_t)] = count;
			if (count <= 0)
				return false;
			int randBuf[2] = {0, count};
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			const int picked = randBuf[0];
			timeWord = (uint32_t)picked;
			slots[0xB4 / sizeof(uint32_t)] = picked;
			if (picked < 0)
				return false;
			CacheScriptNode->_86B4B0((uint32_t)journalId);
			Node* elem = RawListElemNode(storage, picked, elemSize);
			uint32_t buf[3] = {0, (uint32_t)(uintptr_t)elem, arg0};
			node->TriggerGlobalScript(0x17D, buf);
			return thread->HasCallStackRef();
		};

		bool gated = false;
		if (mode == 0 || mode == 1 || mode == 0x1B)
			gated = pickFromList(0x498, 0x106);
		else if (mode == 2 || mode == 3)
			gated = pickFromList(0x48C, 0x103);
		else if (mode == 5 || mode == 0x18 || mode == 0xF)
			gated = pickFromList(0x4A4, 0x109);
		else if (mode == 9 || mode == 0x1E)
			gated = pickFromList(0x4B0, 0x10C);
		else if (mode == 0x16)
			gated = pickFromList(0x4BC, 0x10F);
		if (gated)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x36);
		parameters[0xEC / sizeof(uint32_t)] = timeWord;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x5C0
	//  (@0x4BFDB0, objdump): exits to Decrease when
	//  params+0x100 zero, params+0xD4 set, or Cache[0x274]
	//  params[4] - params+0x104 <= 0x2EE (750). Journal
	//  (0x3C), params+0x104 = that time word, slot46
	//  (byte 0xB8) = 0, slot48 (0xC0) = -1. Cache[0x474]
	//  list count (journaled (0xFD)) into slot44 (0xB0);
	//  count > 0 sets slot46 = 1. Slot46 set: journaled
	//  (0xFD) Rand_integer(count474) into slot49 (0xC4),
	//  journaled (0xFD), element null/equal params+0xE4 ->
	//  Decrease; else journaled (0xFD), slot48 =
	//  elem474[rand], node TriggerGlobal 0x17D (args
	//  {elem, Common[0x84]}), gated, journal (0x34),
	//  params+0xE4 = slot48. Slot46 clear: Cache[0x478]
	//  list (journaled (0xFE)), Rand into slot49
	//  (negative -> slot21=2 + Decrease); journaled (0xFE),
	//  elem478 null -> same exit; Cache[0x5B4] <= 0 ->
	//  journaled Cache (0xE0), Cache[0x400] elem[0] set ->
	//  same exit; params+0xE4 == rand -> same exit;
	//  journaled (0xFE), node TriggerGlobal 0x17D (args
	//  {elem478, Common[0x84]}), gated, journal (0x34),
	//  params+0xE4 = slot49. Ends with Decrease.
	static void State_4BFDB0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		const int elemSize = ListElemSizeDwords(65);

		if (parameters[0x100 / sizeof(uint32_t)] == 0 ||
		    parameters[0xD4 / sizeof(uint32_t)] != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* cache274 = ParamNode(CacheScriptNode, 0x274);
		const int now = (cache274 && cache274->m_Parameters)
			? (int)cache274->m_Parameters[0x4 / sizeof(uint32_t)] : 0;
		if (now - (int)parameters[0x104 / sizeof(uint32_t)] <= 0x2EE)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x3C);
		parameters[0x104 / sizeof(uint32_t)] = (uint32_t)now;
		slots[0xB8 / sizeof(uint32_t)] = 0;
		slots[0xC0 / sizeof(uint32_t)] = -1;

		CacheScriptNode->_86B4B0(0xFD);
		const void* storage474 = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x474 / sizeof(uint32_t)];
		const int count474 = RawListCount(storage474, elemSize);
		slots[0xB0 / sizeof(uint32_t)] = count474;
		if (count474 > 0)
			slots[0xB8 / sizeof(uint32_t)] = 1;

		if (slots[0xB8 / sizeof(uint32_t)] != 0)
		{
			CacheScriptNode->_86B4B0(0xFD);
			int randBuf[2] = {0, count474};
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			const int picked = randBuf[0];
			slots[0xC4 / sizeof(uint32_t)] = picked;
			CacheScriptNode->_86B4B0(0xFD);
			Node* elem = RawListElemNode(storage474, picked, elemSize);
			if (elem)
			{
				slots[0xC0 / sizeof(uint32_t)] = picked;
				if ((int)parameters[0xE4 / sizeof(uint32_t)] != picked)
				{
					CacheScriptNode->_86B4B0(0xFD);
					elem = RawListElemNode(storage474, picked, elemSize);
					uint32_t buf[2] = {(uint32_t)(uintptr_t)elem,
					                   CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)]};
					node->TriggerGlobalScript(0x17D, buf);
					slots = &thread->CurrentLocalSlot(0);
					if (!thread->HasCallStackRef())
					{
						node->_86B4B0(0x34);
						parameters[0xE4 / sizeof(uint32_t)] =
							(uint32_t)slots[0xC0 / sizeof(uint32_t)];
					}
				}
			}
			thread->DecreaseStateMessageCount();
			return;
		}

		CacheScriptNode->_86B4B0(0xFE);
		const void* storage478 = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x478 / sizeof(uint32_t)];
		const int count478 = RawListCount(storage478, elemSize);
		int randBuf[2] = {0, count478};
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		const int picked = randBuf[0];
		slots[0xC4 / sizeof(uint32_t)] = picked;
		bool exitSlot21 = picked < 0;
		if (!exitSlot21)
		{
			CacheScriptNode->_86B4B0(0xFE);
			Node* elem = RawListElemNode(storage478, picked, elemSize);
			if (!elem)
			{
				exitSlot21 = true;
			}
			else if ((int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] <= 0)
			{
				CacheScriptNode->_86B4B0(0xE0);
				const void* storage400 = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x400 / sizeof(uint32_t)];
				if (RawListElemNode(storage400, 0, elemSize))
					exitSlot21 = true;
			}
			if (!exitSlot21 &&
			    (int)parameters[0xE4 / sizeof(uint32_t)] != picked)
			{
				CacheScriptNode->_86B4B0(0xFE);
				elem = RawListElemNode(storage478, picked, elemSize);
				uint32_t buf[2] = {(uint32_t)(uintptr_t)elem,
				                   CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)]};
				node->TriggerGlobalScript(0x17D, buf);
				slots = &thread->CurrentLocalSlot(0);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				node->_86B4B0(0x34);
				parameters[0xE4 / sizeof(uint32_t)] =
					(uint32_t)slots[0xC4 / sizeof(uint32_t)];
			}
			else if ((int)parameters[0xE4 / sizeof(uint32_t)] == picked)
			{
				exitSlot21 = true;
			}
		}
		if (exitSlot21)
			slots[0x54 / sizeof(uint32_t)] = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x4A4
	//  (@0x4BC5D0, objdump): journal (0x2A), params+0xBC = 0.
	//  Cache params[0x5B0] set: TriggerScript (0x4D,0xDE,
	//  {node,0}) on it (gated); params+0xF0 set:
	//  AddScriptProperty(params+0x5C,4,&0) + TriggerScript
	//  (0x49,0xE7,{Cache[0x5B0], Cache[0x228]}) on +0x5C
	//  (gated). Cache params[0x264] params[0x50] set ->
	//  tail. Else struct-res scan (slot11, Cache-chain,
	//  journaled (4), poll 0x62D + TriggerGlobal 0x141 {1},
	//  gated) and params+0x12C entity sweep (slot12,
	//  journaled (0x46), poll 0x62D + TriggerGlobal 0x141
	//  {1}, gated). Tail: args[0] set -> journal (0x2B),
	//  params+0xC0 = 0, TriggerGlobal 0x67 on params+0x48
	//  (gated); params+0x108 set -> Decrease; Cache
	//  params[0x5AC] set -> node TriggerGlobal 0x2A7
	//  (args {word}). Ends with DecreaseStateMessageCount.
	static void State_4BC5D0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};

		node->_86B4B0(0x2A);
		parameters[0xBC / sizeof(uint32_t)] = 0;
		if (CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)] != 0)
		{
			Node* cache5B0 = ParamNode(CacheScriptNode, 0x5B0);
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 0};
			if (cache5B0)
				cache5B0->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
			if (parameters[0xF0 / sizeof(uint32_t)] != 0)
			{
				uint32_t zero = 0;
				Node* emitter = paramNode(0x5C);
				if (emitter)
					emitter->AddScriptProperty(4, &zero);
				uint32_t buf2[2] = {CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)],
				                    CacheScriptNode->m_Parameters[0x228 / sizeof(uint32_t)]};
				if (emitter)
					emitter->TriggerScript(0x49, 0xE7, (const uint8_t*)buf2);
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					goto DECREASE;
			}
		}

		{
			Node* cache264 = ParamNode(CacheScriptNode, 0x264);
			const uint32_t word50 = (cache264 && cache264->m_Parameters)
				? cache264->m_Parameters[0x50 / sizeof(uint32_t)] : 0;
			if (word50 == 0)
			{
				slots[0x2C / sizeof(uint32_t)] = -1;
				GenericResDelete((uint32_t&)slots[1]);
				GenericResReturnNew((uint32_t&)slots[1]);
				const int elem403 = ListElemSizeDwords(403);
				const int elem336 = ListElemSizeDwords(336);
				for (;;)
				{
					Node* chain254 = ParamNode(CacheScriptNode, 0x254);
					Node* chain40 = ParamNode(chain254, 0x40);
					uint32_t listWord = chain40 && chain40->m_Parameters
						? chain40->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
					if (chain40)
						chain40->_86B4B0(4);
					slots = &thread->CurrentLocalSlot(0);
					slots[0x2C / sizeof(uint32_t)] += 1;
					char* outerBuf = RawListBuffer((const void*)(uintptr_t)listWord);
					const void* outerSlot = (outerBuf && elem403 > 0)
						? *(void**)(outerBuf + (size_t)elem403 * 3 * 8) : nullptr;
					const int count = RawListCount(outerSlot, elem336);
					if (slots[0x2C / sizeof(uint32_t)] >= count)
						break;
					GenericResDelete((uint32_t&)slots[1]);
					char* innerBuf = RawListBuffer(outerSlot);
					if (innerBuf && elem336 > 0)
					{
						const uint32_t* elemWords = (const uint32_t*)(innerBuf + (size_t)elem336 * (size_t)slots[0x2C / sizeof(uint32_t)] * 4);
						GenericResCloneWords(elemWords, (uint32_t&)slots[1]);
						uint32_t* structBuf = (uint32_t*)(uintptr_t)slots[1];
						uint32_t word0 = structBuf ? structBuf[0] : 0;
						slots[0x8 / sizeof(uint32_t)] = (int)word0;
						if (word0 != 0)
						{
							uint32_t propWord = 0;
							PollWord_86A6A0((Node*)(uintptr_t)word0, 0x62D, propWord);
							uint32_t buf = 1;
							if (Node* triggerNode = (Node*)(uintptr_t)propWord)
								triggerNode->TriggerGlobalScript(0x141, &buf);
						}
					}
					slots = &thread->CurrentLocalSlot(0);
					if (gatedOut())
						goto DECREASE;
				}

				slots[0x30 / sizeof(uint32_t)] = -1;
				for (;;)
				{
					node->_86B4B0(0x46);
					slots[0x30 / sizeof(uint32_t)] += 1;
					const int elem65 = ListElemSizeDwords(65);
					const void* storage = (const void*)(uintptr_t)parameters[0x12C / sizeof(uint32_t)];
					const int count = RawListCount(storage, elem65);
					if (slots[0x30 / sizeof(uint32_t)] >= count)
						break;
					Node* elem = RawListElemNode(storage, slots[0x30 / sizeof(uint32_t)], elem65);
					slots[0x10 / sizeof(uint32_t)] = (int)(uintptr_t)elem;
					if (!elem)
						continue;
					uint32_t propWord = 0;
					PollWord_86A6A0(elem, 0x62D, propWord);
					uint32_t buf = 1;
					if (Node* triggerNode = (Node*)(uintptr_t)propWord)
						triggerNode->TriggerGlobalScript(0x141, &buf);
					slots = &thread->CurrentLocalSlot(0);
					if (gatedOut())
						goto DECREASE;
				}
			}
		}

		if (args && *(const uint32_t*)args != 0)
		{
			node->_86B4B0(0x2B);
			parameters[0xC0 / sizeof(uint32_t)] = 0;
			if (Node* emitter = paramNode(0x48))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (gatedOut())
				goto DECREASE;
		}
		if (parameters[0x108 / sizeof(uint32_t)] == 0 &&
		    CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] != 0)
		{
			uint32_t buf = CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)];
			node->TriggerGlobalScript(0x2A7, &buf);
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x17D
	//  (@0x4C4D20, objdump): exits to Decrease when
	//  params+0x124 set. args[0] set: HasPropertyId(args0,
	//  Cache params[0x17C]) -- zero result -> Decrease;
	//  TriggerGlobal 0x68B on args0 node (args {result,
	//  args0}; native ecx is the result word -- modelled on
	//  args0 node as the global-dispatch target); result
	//  word rewritten non-zero -> Decrease. params+0xC0 set
	//  -> Decrease. VmCall_4B90F0 probe >= 5 -> Decrease.
	//  slot51 (byte 0xCC) = Cache params[0x244]; args[0]
	//  zero -> Decrease. TriggerScript (0x4F,0xE0,{probe})
	//  on args0; probe word non-zero -> Decrease. Group:
	//  params+0x110 set -> 2, args[1] == Common params[0x84]
	//  -> 3, else 0 (SetGroup on args0). Slots 52/53
	//  (0xD0/0xD4) = 0. Emitter selection by 0x1F2 polls
	//  (params+0x54, then +0x50 with args0 0xE2/Cache[0x5B4]/
	//  params+0x128 conditions, then +0x58, +0x48 (slot53=1),
	//  +0x4C (slot53=1), finally args0 0xE2==1 and +0x50
	//  dead conditions -> +0x50), via the SecuROM thunk
	//  @0x504A continuation (slot52 zero -> Decrease).
	//  Setter args0 0x1E8=0. args[1] zero: args0
	//  Set3DEnabled(0), slot52 SetPos(zero) + SetParent(node),
	//  journal (0x2F), params+0xD0 = 0. Else args[1] ==
	//  Common[0x84]: args0 Set3DEnabled(0); params+0x110
	//  zero -> journal (0x2F), params+0xD0 = 1, slot51 =
	//  Cache[0x248]; journal (0x3F), params+0x110 = 0.
	//  Else args0 Set3DEnabled(1). Common: slot52
	//  SetParent(args1) + SetPos(zero), setter slot52
	//  0x1E8=0, TriggerScript (0x4A,0xE8) on slot52 (gated),
	//  setter slot52 0xE2=0, TriggerScript (0x4D,0xDE,
	//  {node,slot53}) on args0 (gated), AddScriptProperty
	//  slot52 4=1, TriggerGlobal 0xE6 ({args0,slot51}) on
	//  slot52 (gated), TriggerGlobal 0x4F6 on args0 (gated),
	//  GetEndBlockDelayTime (@89AE60 returns 0.0f) ->
	//  journal (0x2D), params+0xC8 = word, Helper_4C38D5.
	//  Ends with DecreaseStateMessageCount.
	static void State_4C4D20(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		const uint32_t* words = (const uint32_t*)args;
		const uint32_t arg0 = words ? words[0] : 0;
		const uint32_t arg1 = words ? words[1] : 0;
		Node* argNode = (Node*)(uintptr_t)arg0;
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		int group = 0;
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};

		if (parameters[0x124 / sizeof(uint32_t)] != 0)
			goto DECREASE;

		if (arg0 != 0)
		{
			int ga[2] = {0, (int)CacheScriptNode->m_Parameters[0x17C / sizeof(uint32_t)]};
			argNode->HasPropertyId(ga);
			if (ga[0] == 0)
				goto DECREASE;
			uint32_t buf[2] = {(uint32_t)ga[0], arg0};
			argNode->TriggerGlobalScript(0x68B, buf);
			if (buf[0] != 0)
				goto DECREASE;
		}

		if (parameters[0xC0 / sizeof(uint32_t)] != 0)
			goto DECREASE;
		{
			ScriptThread::CurrentScriptNode = node;
			int probeOut = 0;
			VmCall_4B90F0(thread, &probeOut);
			if (probeOut >= 5)
				goto DECREASE;
			slots[0xCC / sizeof(uint32_t)] =
				(int)CacheScriptNode->m_Parameters[0x244 / sizeof(uint32_t)];
			if (arg0 == 0)
				goto DECREASE;
			uint32_t buf[2] = {(uint32_t)probeOut, 0};
			argNode->TriggerScript(0x4F, 0xE0, (const uint8_t*)buf);
			slots = &thread->CurrentLocalSlot(0);
			if (buf[0] != 0)
				goto DECREASE;
		}

		if (parameters[0x110 / sizeof(uint32_t)] != 0)
			group = 2;
		else if (arg1 == CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)])
			group = 3;
		SoundSlotSetGroup(argNode, group);

		slots[0xD0 / sizeof(uint32_t)] = 0;
		slots[0xD4 / sizeof(uint32_t)] = 0;
		{
			uint32_t pollWord = 0;
			PollWord_86A6A0(paramNode(0x54), 0x1F2, pollWord);
			if (pollWord == 0)
			{
				slots[0xD0 / sizeof(uint32_t)] = (int)parameters[0x54 / sizeof(uint32_t)];
				goto SLOT52_READY;
			}
			uint32_t poll50 = 0, pollE2 = 0, gaWord = 0;
			PollWord_86A6A0(paramNode(0x50), 0x1F2, poll50);
			PollWord_86A6A0(argNode, 0xE2, pollE2);
			gaWord = poll50 != 0 ? poll50 : pollE2;
			//  Native mid-chain word at [esp+0x30] (ga
			//  result spill reused) gates the +0x50 pick
			//  together with poll50/pollE2/Cache[0x5B4]/
			//  params+0x128; modelled with the poll words.
			if (poll50 == 0 && pollE2 == 0 &&
			    (int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] <= 0 &&
			    parameters[0x128 / sizeof(uint32_t)] == 0)
			{
				slots[0xD0 / sizeof(uint32_t)] = (int)parameters[0x50 / sizeof(uint32_t)];
				goto SLOT52_READY;
			}
			(void)gaWord;
			PollWord_86A6A0(paramNode(0x58), 0x1F2, pollWord);
			if (pollWord == 0)
			{
				slots[0xD0 / sizeof(uint32_t)] = (int)parameters[0x58 / sizeof(uint32_t)];
				goto SLOT52_READY;
			}
			PollWord_86A6A0(paramNode(0x48), 0x1F2, pollWord);
			if (pollWord == 0 &&
			    (int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] <= 0 &&
			    parameters[0x128 / sizeof(uint32_t)] == 0)
			{
				slots[0xD4 / sizeof(uint32_t)] = 1;
				slots[0xD0 / sizeof(uint32_t)] = (int)parameters[0x48 / sizeof(uint32_t)];
				goto SLOT52_READY;
			}
			PollWord_86A6A0(paramNode(0x4C), 0x1F2, pollWord);
			if (pollWord == 0 &&
			    parameters[0xC4 / sizeof(uint32_t)] == 0 &&
			    parameters[0x128 / sizeof(uint32_t)] == 0)
			{
				slots[0xD4 / sizeof(uint32_t)] = 1;
				slots[0xD0 / sizeof(uint32_t)] = (int)parameters[0x4C / sizeof(uint32_t)];
				goto SLOT52_READY;
			}
			{
				uint32_t pollE2b = 0, poll50b = 0;
				PollWord_86A6A0(argNode, 0xE2, pollE2b);
				PollWord_86A6A0(paramNode(0x50), 0x1F2, poll50b);
				if (pollE2b == 1 && poll50b == 0 &&
				    (int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] <= 0 &&
				    parameters[0x128 / sizeof(uint32_t)] == 0)
				{
					slots[0xD0 / sizeof(uint32_t)] = (int)parameters[0x50 / sizeof(uint32_t)];
				}
			}
		}

	SLOT52_READY:
		if (slots[0xD0 / sizeof(uint32_t)] == 0)
			goto DECREASE;

		SetPropWord_86A6C0(argNode, 0x1E8, 0);
		{
			Node* slotNode = (Node*)(uintptr_t)slots[0xD0 / sizeof(uint32_t)];
			if (arg1 == 0)
			{
				SoundSlotSet3DEnabled(argNode, false);
				if (slotNode)
				{
					Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
					slotNode->SetPos(zeroVec);
					slotNode->SetParent(node);
				}
				node->_86B4B0(0x2F);
				parameters[0xD0 / sizeof(uint32_t)] = 0;
			}
			else if (arg1 == CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)])
			{
				SoundSlotSet3DEnabled(argNode, false);
				if (parameters[0x110 / sizeof(uint32_t)] == 0)
				{
					node->_86B4B0(0x2F);
					parameters[0xD0 / sizeof(uint32_t)] = 1;
					slots[0xCC / sizeof(uint32_t)] =
						(int)CacheScriptNode->m_Parameters[0x248 / sizeof(uint32_t)];
				}
				node->_86B4B0(0x3F);
				parameters[0x110 / sizeof(uint32_t)] = 0;
				if (slotNode)
					slotNode->SetParent((Node*)(uintptr_t)arg1);
				if (slotNode)
				{
					Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
					slotNode->SetPos(zeroVec);
				}
			}
			else
			{
				SoundSlotSet3DEnabled(argNode, true);
				if (slotNode)
					slotNode->SetParent((Node*)(uintptr_t)arg1);
				if (slotNode)
				{
					Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
					slotNode->SetPos(zeroVec);
				}
			}

			SetPropWord_86A6C0(slotNode, 0x1E8, 0);
			if (slotNode)
				slotNode->TriggerScript(0x4A, 0xE8, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
			SetPropWord_86A6C0(slotNode, 0xE2, 0);
			{
				uint32_t buf[2] = {(uint32_t)(uintptr_t)node,
				                   (uint32_t)slots[0xD4 / sizeof(uint32_t)]};
				if (argNode)
					argNode->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
			}
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
			{
				uint32_t one = 1;
				if (slotNode)
					slotNode->AddScriptProperty(4, &one);
			}
			{
				uint32_t buf[2] = {arg0, (uint32_t)slots[0xCC / sizeof(uint32_t)]};
				if (slotNode)
					slotNode->TriggerGlobalScript(0xE6, buf);
			}
			if (gatedOut())
				goto DECREASE;
			if (argNode)
				argNode->TriggerGlobalScript(0x4F6, nullptr);
			if (gatedOut())
				goto DECREASE;
			//  GetEndBlockDelayTime (@89AE60) loads the
			//  constant 0.0f ([0x9B3490]); repo impl also
			//  returns 0.f.
			node->_86B4B0(0x2D);
			parameters[0xC8 / sizeof(uint32_t)] = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_4C38D5(thread, 0);
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: modelled StructType self-clone (@0x87AD80
	//  Clone with from == to == &slot): allocates a fresh
	//  buffer of type->Size words, copies the struct words
	//  from *slot, stores the new buffer pointer back into
	//  slot (the source buffer is not freed, matching the
	//  native self-clone sites which then Delete the target
	//  slot's previous struct). Used for the Global[400]
	//  poll structs in State_4C6830.
	static void StructCloneSelf(uint32_t& slot, DataType* type)
	{
		if (!type)
			return;
		uint32_t* src = (uint32_t*)(uintptr_t)slot;
		if (!src)
			return;
		uint32_t* dst = new uint32_t[type->Size]();
		for (uint32_t i = 0; i < type->Size; ++i)
			dst[i] = src[i];
		slot = (uint32_t)(uintptr_t)dst;
	}

	static void StructDeleteSlot(uint32_t& slot)
	{
		delete[] (uint32_t*)(uintptr_t)slot;
	}

	//  Purpose: paired state handler for method 0x2A7
	//  (@0x4C6830, objdump): journal (0x1D), params+0x88 = 1.
	//  Sweep params+0x1C holder entity list (slot74 index,
	//  journaled (2)): elements with property 0xE2 == 1 get
	//  node TriggerGlobal 0x180 (args {elem}, gated).
	//  Journal (2), op3-clear holder list. Journal (0x1B),
	//  params+0x80 = 0, slot75 (byte 0x12C) = Cache
	//  params[0x260]. Poll args[0] property 0: nonzero ->
	//  alt path below. Zero: HasPropertyId(args0, Cache
	//  params[0x198]) -- zero: journal (0x1B), params+0x80=0
	//  to common; nonzero: poll 0x14/0x15/0x14 structs
	//  (journaled (0x14)/(0x15)/(0x14) on args0, clone-self
	//  via Global[400], Delete+store into params+0x18/
	//  +0x20/+0x1C holder), journal (1)/(3)/(2) on node,
	//  Helper_4C4120 (gated). Alt path: poll args0 0x963 ->
	//  params+0x3C (journal (0xA)), poll 2 -> params+0x40
	//  (journal (0xB)), poll 3 -> params+0x44 (journal
	//  (0xC)), StoreMethodInformation (@48CE10) pairing
	//  Handler_4C5900 -> Local_4BA5F0. Common: poll args0
	//  0x963 -> params+0x24 (journal (4)); nonzero:
	//  HasPropertyId(poll, Cache[0x17C]) -- nonzero sets
	//  slot21. Poll 2 -> params+0x28 (journal (5)); +0x30
	//  float > 0: journal (7), params+0x30 = params+0x2C;
	//  else poll 3 -> params+0x30 (journal (7)). Poll 3 ->
	//  params+0x2C (journal (6)). Cache[0x274] time delta
	//  vs params+0xFC < 100 with params+0xF8 set: journals
	//  (6)/(7), params+0x2C/+0x30 = 0. Slot77 (0x134) =
	//  Cache[0x5AC]; Cache journal (0x14B), Cache[0x5AC] =
	//  args[0]; slot78 (0x138) = 0; params+0xC0 set ->
	//  Decrease; else StoreMethodInformation (@48CE10)
	//  pairing Handler_4C5900 -> Handler_4BA960. Ends with
	//  DecreaseStateMessageCount.
	static void State_4C6830(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		const uint32_t arg0 = args ? *(const uint32_t*)args : 0;
		Node* argNode = (Node*)(uintptr_t)arg0;
		DataType* const type400 = (DataType*)GlobalScriptsArray[400];

		node->_86B4B0(0x1D);
		parameters[0x88 / sizeof(uint32_t)] = 1;

		slots[0x128 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			node->_86B4B0(2);
			slots[0x128 / sizeof(uint32_t)] += 1;
			const int elemSize = ListElemSizeDwords(65);
			uint32_t holderWord = parameters[0x1C / sizeof(uint32_t)];
			const void* storage = holderWord
				? (const void*)(uintptr_t)*(const uint32_t*)(uintptr_t)holderWord : nullptr;
			const int count = RawListCount(storage, elemSize);
			if (slots[0x128 / sizeof(uint32_t)] >= count && slots[0x128 / sizeof(uint32_t)] != 0)
			{
				//  Native checks before indexing (jge exit
				//  at first head); the loop-head check below
				//  mirrors it on re-entry.
				if (slots[0x128 / sizeof(uint32_t)] >= count)
					break;
			}
			if (slots[0x128 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x128 / sizeof(uint32_t)], elemSize);
			slots[0x124 / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (!elem)
				continue;
			uint32_t propWord = 0;
			PollWord_86A6A0(elem, 0xE2, propWord);
			if (propWord == 1)
			{
				uint32_t buf = (uint32_t)(uintptr_t)elem;
				node->TriggerGlobalScript(0x180, &buf);
				slots = &thread->CurrentLocalSlot(0);
				if (thread->HasCallStackRef())
					goto DECREASE;
			}
		}

		node->_86B4B0(2);
		{
			uint32_t holderWord = parameters[0x1C / sizeof(uint32_t)];
			uint32_t storageWord = holderWord
				? *(const uint32_t*)(uintptr_t)holderWord : 0;
			EntityListClear(storageWord);
		}
		node->_86B4B0(0x1B);
		parameters[0x80 / sizeof(uint32_t)] = 0;
		slots[0x12C / sizeof(uint32_t)] =
			(int)CacheScriptNode->m_Parameters[0x260 / sizeof(uint32_t)];

		{
			uint32_t poll0 = 0;
			PollWord_869E80(argNode, 0, poll0);
			if (poll0 != 0)
				goto ALT_PATH;
		}
		{
			int ga[2] = {0, (int)CacheScriptNode->m_Parameters[0x198 / sizeof(uint32_t)]};
			if (argNode)
				argNode->HasPropertyId(ga);
			slots = &thread->CurrentLocalSlot(0);
			if (ga[0] == 0)
			{
				node->_86B4B0(0x1B);
				parameters[0x80 / sizeof(uint32_t)] = 0;
				goto COMMON_TAIL;
			}
			uint32_t buf14 = 0;
			PollWord_869E80(argNode, 0x14, buf14);
			if (argNode)
				argNode->_86B4B0(0x14);
			StructCloneSelf(buf14, type400);
			node->_86B4B0(1);
			StructDeleteSlot(parameters[0x18 / sizeof(uint32_t)]);
			parameters[0x18 / sizeof(uint32_t)] = buf14;

			uint32_t buf15 = 0;
			PollWord_869E80(argNode, 0x15, buf15);
			if (argNode)
				argNode->_86B4B0(0x15);
			StructCloneSelf(buf15, type400);
			node->_86B4B0(3);
			StructDeleteSlot(parameters[0x20 / sizeof(uint32_t)]);
			parameters[0x20 / sizeof(uint32_t)] = buf15;

			uint32_t buf14b = 0;
			PollWord_869E80(argNode, 0x14, buf14b);
			if (argNode)
				argNode->_86B4B0(0x14);
			StructCloneSelf(buf14b, type400);
			node->_86B4B0(2);
			StructDeleteSlot(parameters[0x1C / sizeof(uint32_t)]);
			parameters[0x1C / sizeof(uint32_t)] = buf14b;

			ScriptThread::CurrentScriptNode = node;
			Helper_4C4120(thread, 0);
			if (thread->HasCallStackRef())
				goto DECREASE;
		}
		goto COMMON_TAIL;

	ALT_PATH:
		{
			uint32_t poll963 = 0;
			PollWord_86A6A0(argNode, 0x963, poll963);
			node->_86B4B0(0xA);
			parameters[0x3C / sizeof(uint32_t)] = poll963;
			float fval = 0.0f;
			PollFloat_869E80(argNode, 2, fval);
			node->_86B4B0(0xB);
			*(float*)&parameters[0x40 / sizeof(uint32_t)] = fval;
			PollFloat_869E80(argNode, 3, fval);
			node->_86B4B0(0xC);
			*(float*)&parameters[0x44 / sizeof(uint32_t)] = fval;
		}
		thread->StoreMethodInformation(&Handler_4C5900, 0, &Local_4BA5F0, node,
		                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
		goto DECREASE;

	COMMON_TAIL:
		{
			uint32_t poll963 = 0;
			PollWord_86A6A0(argNode, 0x963, poll963);
			node->_86B4B0(4);
			parameters[0x24 / sizeof(uint32_t)] = poll963;
			if (poll963 != 0)
			{
				int ga[2] = {0, (int)CacheScriptNode->m_Parameters[0x17C / sizeof(uint32_t)]};
				((Node*)(uintptr_t)poll963)->HasPropertyId(ga);
				slots = &thread->CurrentLocalSlot(0);
				if (ga[0] != 0)
					slots[0x54 / sizeof(uint32_t)] = 2;
			}
		}
		{
			float fval = 0.0f;
			PollFloat_869E80(argNode, 2, fval);
			node->_86B4B0(5);
			*(float*)&parameters[0x28 / sizeof(uint32_t)] = fval;
			if (*(float*)&parameters[0x30 / sizeof(uint32_t)] > 0.0f)
			{
				node->_86B4B0(7);
				parameters[0x30 / sizeof(uint32_t)] = parameters[0x2C / sizeof(uint32_t)];
			}
			else
			{
				PollFloat_869E80(argNode, 3, fval);
				node->_86B4B0(7);
				*(float*)&parameters[0x30 / sizeof(uint32_t)] = fval;
			}
			PollFloat_869E80(argNode, 3, fval);
			node->_86B4B0(6);
			*(float*)&parameters[0x2C / sizeof(uint32_t)] = fval;
		}
		{
			Node* cache274 = ParamNode(CacheScriptNode, 0x274);
			const int delta = (cache274 && cache274->m_Parameters)
				? (int)cache274->m_Parameters[0x4 / sizeof(uint32_t)] -
				      (int)parameters[0xFC / sizeof(uint32_t)] : 0;
			if (delta < 0x64 && parameters[0xF8 / sizeof(uint32_t)] != 0)
			{
				node->_86B4B0(6);
				*(float*)&parameters[0x2C / sizeof(uint32_t)] = 0.0f;
				node->_86B4B0(7);
				*(float*)&parameters[0x30 / sizeof(uint32_t)] = 0.0f;
			}
		}
		slots[0x134 / sizeof(uint32_t)] =
			(int)CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)];
		CacheScriptNode->_86B4B0(0x14B);
		CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] = arg0;
		slots[0x138 / sizeof(uint32_t)] = 0;
		if (parameters[0xC0 / sizeof(uint32_t)] == 0)
		{
			thread->StoreMethodInformation(&Handler_4C5900, 0, &Handler_4BA960, node,
			                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x397
	//  (@0x4C60F0, objdump): params+0x114 set -> tail
	//  journals (0x40)/(0x43) clearing params+0x114/+0x120,
	//  Decrease. Else journal (0x3D), params+0x108 = 0;
	//  TriggerGlobal 0xDB on params+0x70/+0x74/+0x48
	//  (gated), then 0xDB/0x398-on-+0x60-word pairs on
	//  params+0x48..+0x64 (gated). Struct-res scan (slot70,
	//  Cache-chain, journaled (4), poll 0x62D +
	//  TriggerGlobal 0x141 {0}, gated); params+0x12C entity
	//  sweep (slot71, journaled (0x46), poll 0x62D +
	//  TriggerGlobal 0x141 {0}, gated); Cache params[0x2A8]
	//  sweep (slot72, journaled (0), TriggerGlobal 0xDB,
	//  gated); SendScript -17 (zero args) to Common
	//  params[0x84] params[0x70] (gated); vol group 0 from
	//  Cache params[0x398] prop 0xD. params+0x120 set:
	//  Cache[0x5B4] > 0 -> slot0 = 1, journal (0x42),
	//  params+0x11C = 0, StoreMethodInformation (@48CE10)
	//  Handler_4C5900 -> Local_4C5820, Decrease; else
	//  Cache[0x5AC] set -> node TriggerGlobal 0x2A7 (args
	//  {word}) (gated) to tail journals. Ends with Decrease.
	static void State_4C60F0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};
		auto triggerDB398 = [&](Node* emitter) -> bool
		{
			if (emitter)
				emitter->TriggerGlobalScript(0xDB, nullptr);
			if (gatedOut())
				return true;
			Node* fieldNode = emitter
				? (Node*)(uintptr_t)*(const uint32_t*)((const char*)emitter + 0x60) : nullptr;
			if (fieldNode)
			{
				fieldNode->TriggerGlobalScript(0x398, nullptr);
				if (gatedOut())
					return true;
			}
			return false;
		};

		if (parameters[0x114 / sizeof(uint32_t)] != 0)
			goto TAIL_JOURNALS;

		node->_86B4B0(0x3D);
		parameters[0x108 / sizeof(uint32_t)] = 0;
		if (Node* emitter = paramNode(0x70))
			emitter->TriggerGlobalScript(0xDB, nullptr);
		if (gatedOut())
			goto DECREASE;
		if (Node* emitter = paramNode(0x74))
			emitter->TriggerGlobalScript(0xDB, nullptr);
		if (gatedOut())
			goto DECREASE;
		for (int k = 0; k < 8; ++k)
		{
			if (triggerDB398(paramNode(0x48 + k * 4)))
				goto DECREASE;
			slots = &thread->CurrentLocalSlot(0);
		}

		slots[0x118 / sizeof(uint32_t)] = -1;
		GenericResDelete((uint32_t&)slots[1]);
		GenericResReturnNew((uint32_t&)slots[1]);
		{
			const int elem403 = ListElemSizeDwords(403);
			const int elem336 = ListElemSizeDwords(336);
			for (;;)
			{
				Node* chain254 = ParamNode(CacheScriptNode, 0x254);
				Node* chain40 = ParamNode(chain254, 0x40);
				uint32_t listWord = chain40 && chain40->m_Parameters
					? chain40->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
				if (chain40)
					chain40->_86B4B0(4);
				slots = &thread->CurrentLocalSlot(0);
				slots[0x118 / sizeof(uint32_t)] += 1;
				char* outerBuf = RawListBuffer((const void*)(uintptr_t)listWord);
				const void* outerSlot = (outerBuf && elem403 > 0)
					? *(void**)(outerBuf + (size_t)elem403 * 3 * 8) : nullptr;
				const int count = RawListCount(outerSlot, elem336);
				if (slots[0x118 / sizeof(uint32_t)] >= count)
					break;
				GenericResDelete((uint32_t&)slots[1]);
				char* innerBuf = RawListBuffer(outerSlot);
				if (innerBuf && elem336 > 0)
				{
					const uint32_t* elemWords = (const uint32_t*)(innerBuf + (size_t)elem336 * (size_t)slots[0x118 / sizeof(uint32_t)] * 4);
					GenericResCloneWords(elemWords, (uint32_t&)slots[1]);
					uint32_t* structBuf = (uint32_t*)(uintptr_t)slots[1];
					uint32_t word0 = structBuf ? structBuf[0] : 0;
					slots[0x8 / sizeof(uint32_t)] = (int)word0;
					if (word0 != 0)
					{
						uint32_t propWord = 0;
						PollWord_86A6A0((Node*)(uintptr_t)word0, 0x62D, propWord);
						uint32_t buf = 0;
						if (Node* triggerNode = (Node*)(uintptr_t)propWord)
							triggerNode->TriggerGlobalScript(0x141, &buf);
					}
				}
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					goto DECREASE;
			}
		}

		slots[0x11C / sizeof(uint32_t)] = -1;
		for (;;)
		{
			node->_86B4B0(0x46);
			slots[0x11C / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)parameters[0x12C / sizeof(uint32_t)];
			const int count = RawListCount(storage, elem65);
			if (slots[0x11C / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x11C / sizeof(uint32_t)], elem65);
			slots[0x10 / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (!elem)
				continue;
			uint32_t propWord = 0;
			PollWord_86A6A0(elem, 0x62D, propWord);
			uint32_t buf = 0;
			if (Node* triggerNode = (Node*)(uintptr_t)propWord)
				triggerNode->TriggerGlobalScript(0x141, &buf);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		slots[0x120 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			Node* cache2A8 = ParamNode(CacheScriptNode, 0x2A8);
			uint32_t listWord = cache2A8 && cache2A8->m_Parameters
				? cache2A8->m_Parameters[0x4 / sizeof(uint32_t)] : 0;
			if (cache2A8)
				cache2A8->_86B4B0(0);
			slots[0x120 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)listWord;
			const int count = RawListCount(storage, elem65);
			if (slots[0x120 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x120 / sizeof(uint32_t)], elem65);
			slots[0x3C / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (elem)
				elem->TriggerGlobalScript(0xDB, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* target = ParamNode(common84, 0x70);
			SendScript_869E60(target, -17, nullptr);
		}
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;
		VolGroup(ParamNode(CacheScriptNode, 0x398), 0xD, 0, 1.0f);

		if (parameters[0x120 / sizeof(uint32_t)] != 0)
		{
			if ((int)CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] > 0)
			{
				slots[0] = 1;
				node->_86B4B0(0x42);
				parameters[0x11C / sizeof(uint32_t)] = 0;
				thread->StoreMethodInformation(&Handler_4C5900, 0, &Local_4C5820, node,
				                               Scriptbaked::GetGlobalScriptByName("camera_sound_ctrl"));
				thread->DecreaseStateMessageCount();
				return;
			}
			if (CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] != 0)
			{
				uint32_t buf = CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)];
				node->TriggerGlobalScript(0x2A7, &buf);
				if (gatedOut())
					goto DECREASE;
			}
		}

	TAIL_JOURNALS:
		node->_86B4B0(0x40);
		node->_86B4B0(0x43);
		parameters[0x114 / sizeof(uint32_t)] = 0;
		parameters[0x120 / sizeof(uint32_t)] = 0;

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x3C5
	//  (@0x4C1650, objdump): op3-clear slot20 list(entity).
	//  For emitters params+0x48..+0x64: journaled Cache
	//  _86B4B0(0xD6); when emitter +0x60 word equals Cache
	//  params[0x3D8] list element [98] (byte offset
	//  elemSize*0x188), op9-push that word onto slot20;
	//  else TriggerGlobal 0x67 + TriggerScript (0x4A,0xE8)
	//  on the emitter (gated). Tail journals
	//  0x1E..0x27/0x9/0x8 seeding params+0x8C..+0xB0 =
	//  1/0/1/0/1/0/1/0/1/0 and params+0x38/+0x34 = 0;
	//  journaled Cache (0xD6); TriggerScript (0x50,0xE1,
	//  {slot20 word, 0}) on Cache[0x3D8] element [71]
	//  (byte offset elemSize*0x11C; word1 never stored
	//  natively -- zeroed port-side) (gated); Stop +
	//  Deallocate global streamed sound (tBuiltin). Ends
	//  with DecreaseStateMessageCount.
	static void State_4C1650(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};

		EntityListClear((uint32_t)slots[0x50 / sizeof(uint32_t)]);

		for (int k = 0; k < 8; ++k)
		{
			Node* emitter = paramNode(0x48 + k * 4);
			const uint32_t fieldWord = emitter
				? *(const uint32_t*)((const char*)emitter + 0x60) : 0;
			CacheScriptNode->_86B4B0(0xD6);
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x3D8 / sizeof(uint32_t)];
			const uint32_t elem98 = RawListElemWord(storage, 98, elemSize);
			if (fieldWord == elem98)
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[65];
				uint32_t listWord = (uint32_t)slots[0x50 / sizeof(uint32_t)];
				int* pp[2] = { (int*)(uintptr_t)fieldWord, (int*)&listWord };
				if (listType)
					listType->PerformOperation(9, pp);
				continue;
			}
			if (emitter)
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (gatedOut())
				goto DECREASE;
			if (emitter)
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		node->_86B4B0(0x1E);
		*(float*)&parameters[0x8C / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x1F);
		*(float*)&parameters[0x90 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x20);
		*(float*)&parameters[0x94 / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x21);
		*(float*)&parameters[0x98 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x22);
		*(float*)&parameters[0x9C / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x23);
		*(float*)&parameters[0xA0 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x24);
		*(float*)&parameters[0xA4 / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x25);
		*(float*)&parameters[0xA8 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x26);
		*(float*)&parameters[0xAC / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x27);
		*(float*)&parameters[0xB0 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(9);
		parameters[0x38 / sizeof(uint32_t)] = 0;
		node->_86B4B0(8);
		parameters[0x34 / sizeof(uint32_t)] = 0;

		CacheScriptNode->_86B4B0(0xD6);
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x3D8 / sizeof(uint32_t)];
			Node* elem71 = RawListElemNode(storage, 71, elemSize);
			uint32_t buf[2] = {(uint32_t)slots[0x50 / sizeof(uint32_t)], 0};
			if (elem71)
				elem71->TriggerScript(0x50, 0xE1, (const uint8_t*)buf);
		}
		if (gatedOut())
			goto DECREASE;
		{
			int buf[1] = {0};
			if (tBuiltin)
				tBuiltin->StopGlobalStreamedSound(buf);
			if (tBuiltin)
				tBuiltin->DeallocateGlobalStreamedSound(nullptr);
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x56E
	//  (@0x4BB8F0, objdump): Helper_62E1B0 flag-clear on
	//  {Common params[0x84], Common params[0xAC]} under
	//  CommonScriptNode (gated to Decrease). Struct-res scan
	//  (slot3 index, slot1 struct, Cache-chain, journaled
	//  (4), poll 0x62D + TriggerGlobal 0x140 zero-args,
	//  gated); params+0x12C entity sweep (slot5, journaled
	//  (0x46), poll 0x62D + TriggerGlobal 0x140, gated).
	//  When params+0xC4 and Cache params[0x5B8] set: clone
	//  Cache[0x5BC] list into slot6 (journaled (0x14F)
	//  reads, Delete old slot6), clear clone (op3), op9-push
	//  Cache[0x5B8] node, Cache[0x5B8] re-store (journaled
	//  (0x14E)), then op9-push each clone element back onto
	//  itself (slot8 index/slot7 temp, journaled (0x14F);
	//  native recomputes count per iteration -- snapshot
	//  loop modelled to terminate, see State_4C5E90 note);
	//  journal (0x2C), params+0xC4 = 0, Cache journal
	//  (0x14E), Cache[0x5B8] re-store. Tail: journal (0x2A),
	//  slot9 = 0; journal (0x2B), params+0xBC = 1,
	//  params+0xC0 = 1; TriggerGlobal 0x67 seq on
	//  params+0x48..+0x64 (gated); journals (0x2F)/(0x30)
	//  clearing params+0xD0/+0xD4; journals (0x1E)..(0x27)
	//  seeding params+0x8C..+0xB0 = 1/0 alternating;
	//  TriggerScript (0x4A,0xE8) seq on params+0x48..+0x64
	//  (gated); journaled Cache (0xD6), TriggerScript
	//  (0x50,0xE1,{slot10word,0}) on Cache[0x3D8] elem[71]
	//  (gated); Stop + Deallocate global streamed sound;
	//  journals (8)/(9), params+0x34 = 0, params+0x38 = 0;
	//  poll chain over params+0x48..+0x64 setting remaining
	//  flag words to 1 from the first live poll; then the
	//  SecuROM thunk continuation @0x4BC250 (jmp
	//  *[0x12AEAE4] at @0x4BC246): slot9 set -> journals
	//  (0x31)/(0x32), params+0xD8 = struct word1,
	//  params+0xDC = struct word0, SendScript -4
	//  {node,2,0.1f} to Cache-chain target; else struct
	//  word0 zero -> Decrease, else setters on struct
	//  word0 node (0xBD6 copy from word1 buffer,
	//  Set3DEnabled(0)/SetIsSoloMode(1)/SetGroup(3),
	//  TriggerScript (0x4A,0xE8) on params+0x48/+0x4C
	//  gated, TriggerScript (0x4D,0xDE,{word1,1}) on
	//  word0 node). Ends with DecreaseStateMessageCount.
	static void State_4BB8F0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};

		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			uint32_t pair[2] = {CommonScriptNode->m_Parameters[0x84 / sizeof(uint32_t)],
			                    CommonScriptNode->m_Parameters[0xAC / sizeof(uint32_t)]};
			Helper_62E1B0(thread, pair);
		}
		if (gatedOut())
			goto DECREASE;

		slots[0xC / sizeof(uint32_t)] = -1;
		GenericResDelete((uint32_t&)slots[1]);
		GenericResReturnNew((uint32_t&)slots[1]);
		{
			const int elem403 = ListElemSizeDwords(403);
			const int elem336 = ListElemSizeDwords(336);
			for (;;)
			{
				Node* chain254 = ParamNode(CacheScriptNode, 0x254);
				Node* chain40 = ParamNode(chain254, 0x40);
				uint32_t listWord = chain40 && chain40->m_Parameters
					? chain40->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
				if (chain40)
					chain40->_86B4B0(4);
				slots = &thread->CurrentLocalSlot(0);
				slots[0xC / sizeof(uint32_t)] += 1;
				char* outerBuf = RawListBuffer((const void*)(uintptr_t)listWord);
				const void* outerSlot = (outerBuf && elem403 > 0)
					? *(void**)(outerBuf + (size_t)elem403 * 3 * 8) : nullptr;
				const int count = RawListCount(outerSlot, elem336);
				if (slots[0xC / sizeof(uint32_t)] >= count)
					break;
				GenericResDelete((uint32_t&)slots[1]);
				char* innerBuf = RawListBuffer(outerSlot);
				if (innerBuf && elem336 > 0)
				{
					const uint32_t* elemWords = (const uint32_t*)(innerBuf + (size_t)elem336 * (size_t)slots[0xC / sizeof(uint32_t)] * 4);
					GenericResCloneWords(elemWords, (uint32_t&)slots[1]);
					uint32_t* structBuf = (uint32_t*)(uintptr_t)slots[1];
					uint32_t word0 = structBuf ? structBuf[0] : 0;
					slots[0x8 / sizeof(uint32_t)] = (int)word0;
					if (word0 != 0)
					{
						uint32_t propWord = 0;
						PollWord_86A6A0((Node*)(uintptr_t)word0, 0x62D, propWord);
						if (Node* triggerNode = (Node*)(uintptr_t)propWord)
							triggerNode->TriggerGlobalScript(0x140, nullptr);
					}
				}
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					goto DECREASE;
			}
		}

		slots[0x14 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			node->_86B4B0(0x46);
			slots = &thread->CurrentLocalSlot(0);
			slots[0x14 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)parameters[0x12C / sizeof(uint32_t)];
			const int count = RawListCount(storage, elem65);
			if (slots[0x14 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x14 / sizeof(uint32_t)], elem65);
			slots[0x10 / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (!elem)
				continue;
			uint32_t propWord = 0;
			PollWord_86A6A0(elem, 0x62D, propWord);
			if (Node* triggerNode = (Node*)(uintptr_t)propWord)
				triggerNode->TriggerGlobalScript(0x140, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		if (parameters[0xC4 / sizeof(uint32_t)] != 0 &&
		    CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] != 0)
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			CacheScriptNode->_86B4B0(0x14F);
			uint32_t cloneWord = CacheScriptNode->m_Parameters[0x5BC / sizeof(uint32_t)];
			uint32_t tempWord = cloneWord;
			if (listType)
				listType->Clone((const int*)&tempWord, (int*)&tempWord);
			cloneWord = tempWord;
			EntityListDeleteWord((uint32_t&)slots[6]);
			slots[6] = (int)cloneWord;
			slots[7] = 0;

			CacheScriptNode->_86B4B0(0x14F);
			EntityListClear(cloneWord);
			CacheScriptNode->_86B4B0(0x14F);
			{
				uint32_t valueWord = CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)];
				uint32_t word = cloneWord;
				int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&word };
				if (listType)
					listType->PerformOperation(9, pp);
			}
			CacheScriptNode->_86B4B0(0x14E);
			CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] =
				CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)];

			slots[0x20 / sizeof(uint32_t)] = 0;
			const int elemSize2 = ListElemSizeDwords(65);
			const void* storage6 = (const void*)(uintptr_t)slots[6];
			const int count6 = RawListCount(storage6, elemSize2);
			for (int i = 0; i < count6; ++i)
			{
				const uint32_t elemWord = RawListElemWord(storage6, i, elemSize2);
				slots[0x1C / sizeof(uint32_t)] = (int)elemWord;
				CacheScriptNode->_86B4B0(0x14F);
				uint32_t word = cloneWord;
				int* pp[2] = { (int*)(uintptr_t)elemWord, (int*)&word };
				if (listType)
					listType->PerformOperation(9, pp);
				slots[0x20 / sizeof(uint32_t)] = i + 1;
			}
			node->_86B4B0(0x2C);
			parameters[0xC4 / sizeof(uint32_t)] = 0;
			CacheScriptNode->_86B4B0(0x14E);
			CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] =
				CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)];
		}

		node->_86B4B0(0x2A);
		slots[0x24 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x2B);
		parameters[0xBC / sizeof(uint32_t)] = 1;
		parameters[0xC0 / sizeof(uint32_t)] = 1;
		for (int k = 0; k < 8; ++k)
		{
			if (Node* emitter = paramNode(0x48 + k * 4))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (gatedOut())
				goto DECREASE;
		}
		node->_86B4B0(0x2F);
		node->_86B4B0(0x30);
		parameters[0xD0 / sizeof(uint32_t)] = 0;
		parameters[0xD4 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x1E);
		*(float*)&parameters[0x8C / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x1F);
		*(float*)&parameters[0x90 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x20);
		*(float*)&parameters[0x94 / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x21);
		*(float*)&parameters[0x98 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x22);
		*(float*)&parameters[0x9C / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x23);
		*(float*)&parameters[0xA0 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x24);
		*(float*)&parameters[0xA4 / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x25);
		*(float*)&parameters[0xA8 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x26);
		*(float*)&parameters[0xAC / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x27);
		*(float*)&parameters[0xB0 / sizeof(uint32_t)] = 0.0f;
		for (int k = 0; k < 8; ++k)
		{
			if (Node* emitter = paramNode(0x48 + k * 4))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;
		}

		CacheScriptNode->_86B4B0(0xD6);
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x3D8 / sizeof(uint32_t)];
			Node* elem71 = RawListElemNode(storage, 71, elemSize);
			uint32_t buf = (uint32_t)slots[0x28 / sizeof(uint32_t)];
			if (elem71)
				elem71->TriggerScript(0x50, 0xE1, (const uint8_t*)&buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;
		{
			int buf[1] = {0};
			if (tBuiltin)
				tBuiltin->StopGlobalStreamedSound(buf);
			if (tBuiltin)
				tBuiltin->DeallocateGlobalStreamedSound(nullptr);
		}
		node->_86B4B0(8);
		parameters[0x34 / sizeof(uint32_t)] = 0;
		node->_86B4B0(9);
		parameters[0x38 / sizeof(uint32_t)] = 0;

		{
			//  Poll chain: flag words on the stack are set
			//  to 1 for emitters from the first live poll
			//  onward (native stack slots at [esp+0x24..]);
			//  modelled as locals (the SecuROM thunk
			//  continuation reads them via slotbase).
			uint32_t flags[8] = {0, 0, 0, 0, 0, 0, 0, 0};
			bool stopPolling = false;
			for (int k = 0; k < 8 && !stopPolling; ++k)
			{
				uint32_t pollWord = 0;
				PollWord_86A6A0(paramNode(0x48 + k * 4), 0x1F2, pollWord);
				if (pollWord != 0)
				{
					for (int j = k; j < 8; ++j)
						flags[j] = 1;
					stopPolling = true;
				}
			}
			(void)flags;
		}

		// The caller supplies {sound slot, allocation callback node}; local
		// slot 1 belongs to the resource scan and is not this request.
		if (slots[0x24 / sizeof(uint32_t)] != 0)
		{
			uint32_t* const structBuf = (uint32_t*)args;
			node->_86B4B0(0x31);
			parameters[0xD8 / sizeof(uint32_t)] = structBuf ? structBuf[1] : 0;
			node->_86B4B0(0x32);
			parameters[0xDC / sizeof(uint32_t)] = structBuf ? structBuf[0] : 0;
			Node* chain = ParamNode(CacheScriptNode, 0x254);
			Node* target = ParamNode(chain, 0x50);
			uint32_t buf[3] = {(uint32_t)(uintptr_t)node, 2,
			                   *(const uint32_t*)(const float[]){0.1f}};
			SendScript_869E60(target, -4, buf);
			goto DECREASE;
		}
		{
			uint32_t* const structBuf = (uint32_t*)args;
			Node* slotNode = structBuf ? (Node*)(uintptr_t)structBuf[0] : nullptr;
			if (!slotNode)
				goto DECREASE;
			SetProp_86A6C0(paramNode(0x48), 0xBD6, &structBuf[1]);
			SoundSlotSet3DEnabled(slotNode, false);
			SoundSlotSetSoloMode(slotNode, true);
			SoundSlotSetGroup(slotNode, 3);
			if (Node* emitter = paramNode(0x48))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;
			if (Node* emitter = paramNode(0x4C))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;
			uint32_t buf[2] = {structBuf ? structBuf[1] : 0, 1};
			slotNode->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x3AD
	//  (@0x4BE0A0, objdump): journal (0x44), params+0x124=0,
	//  node TriggerGlobal 0x397 (gated); vol group 0 (Cache
	//  +0x398 prop 0xD); journal (0x40), params+0x114=0; vol
	//  group 1 (prop 0xE); journal (0x2B), params+0xC0=0.
	//  Struct scan A (slot28, Cache-chain, journaled (4),
	//  poll 0x62D + TriggerGlobal 0x141 {1}, gated); entity
	//  sweep A (slot29, journaled (0x46), poll 0x62D +
	//  TriggerGlobal 0x141 {1}, gated). TriggerGlobal 0xDB
	//  on params+0x48 (gated) and +0x58 (gated) + 0x398 on
	//  +0x58 +0x60 word when set (gated). Cache[0x5B0] set:
	//  TriggerScript (0x4D,0xDE,{node,0}) on it (gated);
	//  params+0xF0 set: AddScriptProperty(params+0x48,4,&0)
	//  + TriggerScript (0x49,0xE7,{Cache[0x5B0],Cache[0x228]})
	//  on params+0x5C (gated). Struct scan B (slot30) and
	//  entity sweep B (slot31) as A. Cache[0x2A8] sweep
	//  (slot32, journaled (0), TriggerGlobal 0xDB, gated).
	//  SendScript -17 (zero args) to Common[0x84] params
	//  [0x70] (gated); vol group 0 again. params+0x118 set:
	//  node TriggerGlobal 0x17D (args {word,0}) (gated).
	//  Journal (0x41), params+0x118 = 0. Cache[0x5AC] set:
	//  node TriggerGlobal 0x2A7 (args {word}) (gated) to
	//  AddProperty tail. Else: journaled Cache (0x152);
	//  string-compare Cache[0x5C8] vs "" (tSTRING op2) --
	//  equal -> AddProperty tail; else GetScene, journaled
	//  (0x152), FindNode(Cache[0x5C8] name) on scene into
	//  slot27 (byte 0x6C) (gated, null -> tail); journaled
	//  (0x151), FindNode(Cache[0x5C4] name) on slot27 node,
	//  journaled Cache (0x14B), Cache[0x5AC] = 0 (the fifth
	//  word from the [esp+0x10] spill in the zero branch),
	//  gated; Cache[0x5AC] reloaded set -> node
	//  TriggerGlobal 0x2A7 (args {word}) (gated) to tail.
	//  AddProperty tail: Global[184] AddProperty(Cache,
	//  0x151, "") and (Cache, 0x152, ""). Ends with Decrease.
	static void State_4BE0A0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};
		auto structScan = [&](int indexOffset)
		{
			const int elem403 = ListElemSizeDwords(403);
			const int elem336 = ListElemSizeDwords(336);
			for (;;)
			{
				Node* chain254 = ParamNode(CacheScriptNode, 0x254);
				Node* chain40 = ParamNode(chain254, 0x40);
				uint32_t listWord = chain40 && chain40->m_Parameters
					? chain40->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
				if (chain40)
					chain40->_86B4B0(4);
				slots = &thread->CurrentLocalSlot(0);
				slots[indexOffset / sizeof(uint32_t)] += 1;
				char* outerBuf = RawListBuffer((const void*)(uintptr_t)listWord);
				const void* outerSlot = (outerBuf && elem403 > 0)
					? *(void**)(outerBuf + (size_t)elem403 * 3 * 8) : nullptr;
				const int count = RawListCount(outerSlot, elem336);
				if (slots[indexOffset / sizeof(uint32_t)] >= count)
					break;
				GenericResDelete((uint32_t&)slots[1]);
				char* innerBuf = RawListBuffer(outerSlot);
				if (innerBuf && elem336 > 0)
				{
					const uint32_t* elemWords = (const uint32_t*)(innerBuf + (size_t)elem336 * (size_t)slots[indexOffset / sizeof(uint32_t)] * 4);
					GenericResCloneWords(elemWords, (uint32_t&)slots[1]);
					uint32_t* structBuf = (uint32_t*)(uintptr_t)slots[1];
					uint32_t word0 = structBuf ? structBuf[0] : 0;
					slots[0x8 / sizeof(uint32_t)] = (int)word0;
					if (word0 != 0)
					{
						uint32_t propWord = 0;
						PollWord_86A6A0((Node*)(uintptr_t)word0, 0x62D, propWord);
						uint32_t buf = 1;
						if (Node* triggerNode = (Node*)(uintptr_t)propWord)
							triggerNode->TriggerGlobalScript(0x141, &buf);
					}
				}
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					break;
			}
		};
		auto entitySweep = [&](int indexOffset)
		{
			for (;;)
			{
				node->_86B4B0(0x46);
				slots = &thread->CurrentLocalSlot(0);
				slots[indexOffset / sizeof(uint32_t)] += 1;
				const int elem65 = ListElemSizeDwords(65);
				const void* storage = (const void*)(uintptr_t)parameters[0x12C / sizeof(uint32_t)];
				const int count = RawListCount(storage, elem65);
				if (slots[indexOffset / sizeof(uint32_t)] >= count)
					break;
				Node* elem = RawListElemNode(storage, slots[indexOffset / sizeof(uint32_t)], elem65);
				slots[0x10 / sizeof(uint32_t)] = (int)(uintptr_t)elem;
				if (!elem)
					continue;
				uint32_t propWord = 0;
				PollWord_86A6A0(elem, 0x62D, propWord);
				uint32_t buf = 1;
				if (Node* triggerNode = (Node*)(uintptr_t)propWord)
					triggerNode->TriggerGlobalScript(0x141, &buf);
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					break;
			}
		};

		node->_86B4B0(0x44);
		parameters[0x124 / sizeof(uint32_t)] = 0;
		node->TriggerGlobalScript(0x397, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;
		VolGroup(ParamNode(CacheScriptNode, 0x398), 0xD, 0, 1.0f);
		node->_86B4B0(0x40);
		parameters[0x114 / sizeof(uint32_t)] = 0;
		VolGroup(ParamNode(CacheScriptNode, 0x398), 0xE, 1, 1.0f);
		node->_86B4B0(0x2B);
		parameters[0xC0 / sizeof(uint32_t)] = 0;

		slots[0x70 / sizeof(uint32_t)] = -1;
		GenericResDelete((uint32_t&)slots[1]);
		GenericResReturnNew((uint32_t&)slots[1]);
		structScan(0x70);
		if (gatedOut())
			goto DECREASE;
		slots[0x74 / sizeof(uint32_t)] = -1;
		entitySweep(0x74);
		if (gatedOut())
			goto DECREASE;

		if (Node* emitter = paramNode(0x48))
			emitter->TriggerGlobalScript(0xDB, nullptr);
		if (gatedOut())
			goto DECREASE;
		if (Node* emitter = paramNode(0x58))
			emitter->TriggerGlobalScript(0xDB, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;
		{
			Node* emitter58 = paramNode(0x58);
			Node* fieldNode = emitter58
				? (Node*)(uintptr_t)*(const uint32_t*)((const char*)emitter58 + 0x60) : nullptr;
			if (fieldNode)
			{
				fieldNode->TriggerGlobalScript(0x398, nullptr);
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					goto DECREASE;
			}
		}

		if (CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)] != 0)
		{
			Node* cache5B0 = ParamNode(CacheScriptNode, 0x5B0);
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 0};
			if (cache5B0)
				cache5B0->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
			if (parameters[0xF0 / sizeof(uint32_t)] != 0)
			{
				uint32_t zero = 0;
				Node* emitter48 = paramNode(0x48);
				if (emitter48)
					emitter48->AddScriptProperty(4, &zero);
				uint32_t buf2[2] = {CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)],
				                    CacheScriptNode->m_Parameters[0x228 / sizeof(uint32_t)]};
				Node* emitter5C = paramNode(0x5C);
				if (emitter5C)
					emitter5C->TriggerScript(0x49, 0xE7, (const uint8_t*)buf2);
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					goto DECREASE;
			}
		}

		slots[0x78 / sizeof(uint32_t)] = -1;
		GenericResDelete((uint32_t&)slots[1]);
		GenericResReturnNew((uint32_t&)slots[1]);
		structScan(0x78);
		if (gatedOut())
			goto DECREASE;
		slots[0x7C / sizeof(uint32_t)] = -1;
		entitySweep(0x7C);
		if (gatedOut())
			goto DECREASE;

		slots[0x80 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			Node* cache2A8 = ParamNode(CacheScriptNode, 0x2A8);
			uint32_t listWord = cache2A8 && cache2A8->m_Parameters
				? cache2A8->m_Parameters[0x4 / sizeof(uint32_t)] : 0;
			if (cache2A8)
				cache2A8->_86B4B0(0);
			slots = &thread->CurrentLocalSlot(0);
			slots[0x80 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)listWord;
			const int count = RawListCount(storage, elem65);
			if (slots[0x80 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x80 / sizeof(uint32_t)], elem65);
			slots[0x3C / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (elem)
				elem->TriggerGlobalScript(0xDB, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* target = ParamNode(common84, 0x70);
			SendScript_869E60(target, -17, nullptr);
		}
		if (gatedOut())
			goto DECREASE;
		VolGroup(ParamNode(CacheScriptNode, 0x398), 0xD, 0, 1.0f);

		if (parameters[0x118 / sizeof(uint32_t)] != 0)
		{
			uint32_t buf[2] = {parameters[0x118 / sizeof(uint32_t)], 0};
			node->TriggerGlobalScript(0x17D, buf);
			if (gatedOut())
				goto DECREASE;
		}
		node->_86B4B0(0x41);
		parameters[0x118 / sizeof(uint32_t)] = 0;

		if (CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] != 0)
		{
			uint32_t buf = CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)];
			node->TriggerGlobalScript(0x2A7, &buf);
			if (gatedOut())
				goto DECREASE;
			goto ADDPROPERTY_TAIL;
		}

		CacheScriptNode->_86B4B0(0x152);
		{
			const char* nameString = (const char*)(uintptr_t)CacheScriptNode->m_Parameters[0x5C8 / sizeof(uint32_t)];
			if (nameString && nameString[0] != '\0')
			{
				Entity* scene = node->GetScene();
				CacheScriptNode->_86B4B0(0x152);
				Node* found = nullptr;
				if (scene)
				{
					int findArgs[2] = {0, (int)nameString};
					((Node*)scene)->FindNode_Impl(findArgs);
					found = (Node*)(uintptr_t)(uint32_t)findArgs[0];
				}
				slots = &thread->CurrentLocalSlot(0);
				slots[0x6C / sizeof(uint32_t)] = (int)(uintptr_t)found;
				if (gatedOut())
					goto DECREASE;
				if (found)
				{
					CacheScriptNode->_86B4B0(0x151);
					const char* name2 = (const char*)(uintptr_t)CacheScriptNode->m_Parameters[0x5C4 / sizeof(uint32_t)];
					Node* found2 = nullptr;
					if (name2)
					{
						int findArgs[2] = {0, (int)name2};
						found->FindNode_Impl(findArgs);
						found2 = (Node*)(uintptr_t)(uint32_t)findArgs[0];
					}
					(void)found2;
					CacheScriptNode->_86B4B0(0x14B);
					CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] = 0;
					if (gatedOut())
						goto DECREASE;
					if (CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] != 0)
					{
						uint32_t buf = CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)];
						node->TriggerGlobalScript(0x2A7, &buf);
						if (gatedOut())
							goto DECREASE;
					}
				}
			}
		}

	ADDPROPERTY_TAIL:
		{
			Scriptbaked* script184 = (Scriptbaked*)GlobalScriptsArray[184];
			const char* emptyStr = "";
			uint32_t word = (uint32_t)(uintptr_t)emptyStr;
			if (script184)
				script184->AddProperty(CacheScriptNode, 0x151, (const int*)&word);
			if (script184)
				script184->AddProperty(CacheScriptNode, 0x152, (const int*)&word);
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x3A3
	//  (@0x4BD820, objdump): journal (0x44), params+0x124=0,
	//  node TriggerGlobal 0x397 (gated); vol groups
	//  0xD/0xE/0xB/0xC -> groups 0..3 from Cache+0x398;
	//  journals (0x40)/(0x2B), params+0x114/+0xC0 = 0;
	//  op3-clear slot20 list(entity); TriggerScript
	//  (0x4A,0xE8) seq on params+0x48..+0x64 (gated);
	//  struct scan (slot24, Cache-chain, journaled (4),
	//  poll 0x62D + TriggerGlobal 0x141 {1}, gated);
	//  entity sweep A (slot25, journaled (0x46), poll 0x62D
	//  + TriggerGlobal 0x141 {1}, gated); Cache[0x2A8]
	//  sweep (slot26, journaled (0), TriggerGlobal 0xDB,
	//  gated); SendScript -17 (zero args) to Common[0x84]
	//  params[0x70] (gated); vol group 0 again; journaled
	//  Cache (0xD6); TriggerScript (0x50,0xE1,{slot20word,
	//  0}) on Cache[0x3D8] elem[71] (gated). Cache[0x5B0]
	//  set: TriggerScript (0x4D,0xDE,{node,0}) on it
	//  (gated). Cache[0x5B8] set: node TriggerGlobal 0x23B
	//  (args {word,0,node}) (gated). Cache[0x5AC] set: node
	//  TriggerGlobal 0x2A7 (args {word}) (gated) to
	//  AddProperty tail. Else: journaled Cache (0x152);
	//  string-compare Cache[0x5C8] vs "" -- equal ->
	//  AddProperty tail; else GetScene, journaled (0x152),
	//  FindNode(Cache[0x5C8]) on scene into slot27 (gated,
	//  null -> tail); journaled (0x151), FindNode(Cache
	//  [0x5C4]) on slot27, journaled Cache (0x14B),
	//  Cache[0x5AC] = 0, gated; Cache[0x5AC] set -> node
	//  TriggerGlobal 0x2A7 (args {word}) (gated) to tail.
	//  AddProperty tail: Global[184] AddProperty(Cache,
	//  0x151,"") + (Cache,0x152,""). Ends with Decrease.
	static void State_4BD820(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};

		node->_86B4B0(0x44);
		parameters[0x124 / sizeof(uint32_t)] = 0;
		node->TriggerGlobalScript(0x397, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;
		VolGroupsCache398();
		node->_86B4B0(0x40);
		node->_86B4B0(0x2B);
		parameters[0x114 / sizeof(uint32_t)] = 0;
		parameters[0xC0 / sizeof(uint32_t)] = 0;
		EntityListClear((uint32_t)slots[0x50 / sizeof(uint32_t)]);

		for (int k = 0; k < 8; ++k)
		{
			if (Node* emitter = paramNode(0x48 + k * 4))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;
		}
		slots = &thread->CurrentLocalSlot(0);

		slots[0x60 / sizeof(uint32_t)] = -1;
		GenericResDelete((uint32_t&)slots[1]);
		GenericResReturnNew((uint32_t&)slots[1]);
		{
			const int elem403 = ListElemSizeDwords(403);
			const int elem336 = ListElemSizeDwords(336);
			for (;;)
			{
				Node* chain254 = ParamNode(CacheScriptNode, 0x254);
				Node* chain40 = ParamNode(chain254, 0x40);
				uint32_t listWord = chain40 && chain40->m_Parameters
					? chain40->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
				if (chain40)
					chain40->_86B4B0(4);
				slots = &thread->CurrentLocalSlot(0);
				slots[0x60 / sizeof(uint32_t)] += 1;
				char* outerBuf = RawListBuffer((const void*)(uintptr_t)listWord);
				const void* outerSlot = (outerBuf && elem403 > 0)
					? *(void**)(outerBuf + (size_t)elem403 * 3 * 8) : nullptr;
				const int count = RawListCount(outerSlot, elem336);
				if (slots[0x60 / sizeof(uint32_t)] >= count)
					break;
				GenericResDelete((uint32_t&)slots[1]);
				char* innerBuf = RawListBuffer(outerSlot);
				if (innerBuf && elem336 > 0)
				{
					const uint32_t* elemWords = (const uint32_t*)(innerBuf + (size_t)elem336 * (size_t)slots[0x60 / sizeof(uint32_t)] * 4);
					GenericResCloneWords(elemWords, (uint32_t&)slots[1]);
					uint32_t* structBuf = (uint32_t*)(uintptr_t)slots[1];
					uint32_t word0 = structBuf ? structBuf[0] : 0;
					slots[0x8 / sizeof(uint32_t)] = (int)word0;
					if (word0 != 0)
					{
						uint32_t propWord = 0;
						PollWord_86A6A0((Node*)(uintptr_t)word0, 0x62D, propWord);
						uint32_t buf = 1;
						if (Node* triggerNode = (Node*)(uintptr_t)propWord)
							triggerNode->TriggerGlobalScript(0x141, &buf);
					}
				}
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					goto DECREASE;
			}
		}

		slots[0x64 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			node->_86B4B0(0x46);
			slots[0x64 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)parameters[0x12C / sizeof(uint32_t)];
			const int count = RawListCount(storage, elem65);
			if (slots[0x64 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x64 / sizeof(uint32_t)], elem65);
			slots[0x10 / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (!elem)
				continue;
			uint32_t propWord = 0;
			PollWord_86A6A0(elem, 0x62D, propWord);
			uint32_t buf = 1;
			if (Node* triggerNode = (Node*)(uintptr_t)propWord)
				triggerNode->TriggerGlobalScript(0x141, &buf);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		slots[0x68 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			Node* cache2A8 = ParamNode(CacheScriptNode, 0x2A8);
			uint32_t listWord = cache2A8 && cache2A8->m_Parameters
				? cache2A8->m_Parameters[0x4 / sizeof(uint32_t)] : 0;
			if (cache2A8)
				cache2A8->_86B4B0(0);
			slots[0x68 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)listWord;
			const int count = RawListCount(storage, elem65);
			if (slots[0x68 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x68 / sizeof(uint32_t)], elem65);
			slots[0x3C / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (elem)
				elem->TriggerGlobalScript(0xDB, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* target = ParamNode(common84, 0x70);
			SendScript_869E60(target, -17, nullptr);
		}
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;
		VolGroup(ParamNode(CacheScriptNode, 0x398), 0xD, 0, 1.0f);

		CacheScriptNode->_86B4B0(0xD6);
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x3D8 / sizeof(uint32_t)];
			Node* elem71 = RawListElemNode(storage, 71, elemSize);
			uint32_t buf[2] = {(uint32_t)slots[0x50 / sizeof(uint32_t)], 0};
			if (elem71)
				elem71->TriggerScript(0x50, 0xE1, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;

		if (CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)] != 0)
		{
			Node* cache5B0 = ParamNode(CacheScriptNode, 0x5B0);
			uint32_t buf[2] = {(uint32_t)(uintptr_t)node, 0};
			if (cache5B0)
				cache5B0->TriggerScript(0x4D, 0xDE, (const uint8_t*)buf);
			if (gatedOut())
				goto DECREASE;
		}
		if (CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)] != 0)
		{
			uint32_t buf[3] = {CacheScriptNode->m_Parameters[0x5B8 / sizeof(uint32_t)],
			                   0, (uint32_t)(uintptr_t)node};
			node->TriggerGlobalScript(0x23B, buf);
			if (gatedOut())
				goto DECREASE;
		}
		if (CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] != 0)
		{
			uint32_t buf = CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)];
			node->TriggerGlobalScript(0x2A7, &buf);
			if (gatedOut())
				goto DECREASE;
			goto ADDPROPERTY_TAIL;
		}

		CacheScriptNode->_86B4B0(0x152);
		{
			const char* nameString = (const char*)(uintptr_t)CacheScriptNode->m_Parameters[0x5C8 / sizeof(uint32_t)];
			if (nameString && nameString[0] != '\0')
			{
				Entity* scene = node->GetScene();
				CacheScriptNode->_86B4B0(0x152);
				Node* found = nullptr;
				if (scene)
				{
					int findArgs[2] = {0, (int)nameString};
					((Node*)scene)->FindNode_Impl(findArgs);
					found = (Node*)(uintptr_t)(uint32_t)findArgs[0];
				}
				slots = &thread->CurrentLocalSlot(0);
				slots[0x6C / sizeof(uint32_t)] = (int)(uintptr_t)found;
				if (gatedOut())
					goto DECREASE;
				if (found)
				{
					CacheScriptNode->_86B4B0(0x151);
					const char* name2 = (const char*)(uintptr_t)CacheScriptNode->m_Parameters[0x5C4 / sizeof(uint32_t)];
					if (name2)
					{
						int findArgs[2] = {0, (int)name2};
						found->FindNode_Impl(findArgs);
					}
					CacheScriptNode->_86B4B0(0x14B);
					CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] = 0;
					if (gatedOut())
						goto DECREASE;
					if (CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)] != 0)
					{
						uint32_t buf = CacheScriptNode->m_Parameters[0x5AC / sizeof(uint32_t)];
						node->TriggerGlobalScript(0x2A7, &buf);
						if (gatedOut())
							goto DECREASE;
					}
				}
			}
		}

	ADDPROPERTY_TAIL:
		{
			Scriptbaked* script184 = (Scriptbaked*)GlobalScriptsArray[184];
			const char* emptyStr = "";
			uint32_t word = (uint32_t)(uintptr_t)emptyStr;
			if (script184)
				script184->AddProperty(CacheScriptNode, 0x151, (const int*)&word);
			if (script184)
				script184->AddProperty(CacheScriptNode, 0x152, (const int*)&word);
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state handler for method 0x3AC
	//  (@0x4BC9C0, objdump): journal (0x44), params+0x124=1.
	//  Params+0x70 then +0x74 live checks (poll 0x1F2, +0x60
	//  word, poll 0xE2 on it): TriggerGlobal 0x7E (gated).
	//  Struct scan A (slot13 index, Cache-chain, journaled
	//  (4), poll 0x62D + TriggerGlobal 0x140 zero-args,
	//  gated); entity sweep A (slot14, journaled (0x46),
	//  poll 0x62D + TriggerGlobal 0x140, gated); Cache
	//  [0x2A8] sweep (slot15, journaled (0), TriggerGlobal
	//  0x7E, gated); SendScript -16 (zero args) to Common
	//  params[0x84] params[0x70] (gated). Journal (0x41),
	//  params+0x118 = 0. Params+0x10C zero: poll
	//  params+0x50 live with +0x60 word whose SoundSlot
	//  flags word at +0xA8 has bit17 clear -> journal
	//  (0x41), params+0x118 = word; same for +0x54. Slot
	//  flags 17/18/19 derived from params+0xBC/+0xC0,
	//  params+0xD4, params+0xC4, params+0x10C and slot0
	//  word (see code); op3-clear slot20 list(entity);
	//  SendScript -3 (zero args) to Cache-chain
	//  params[0x254]/params[0x64] (gated). Slot0 word
	//  nonzero -> slot21 = 2; else Cache journal (0x14D),
	//  Cache[0x5B4] = slot19 flag. Slot19 set: op9-push
	//  params+0x48 +0x60 word onto slot20; else
	//  TriggerGlobal 0x67 on params+0x48 (gated).
	//  TriggerGlobal 0x67 on params+0x4C (gated).
	//  Params+0x10C zero: TriggerGlobal 0x67 on params+0x50
	//  (gated); else op9-push its +0x60 word onto slot20.
	//  TriggerGlobal 0x67 on params+0x54 (gated). Slot18
	//  set: op9-push params+0x58 +0x60 word onto slot20;
	//  else TriggerGlobal 0x67 on params+0x58 (gated).
	//  Journal (0x37), params+0xF0 = 0; Cache[0x5B0] set
	//  with params+0x5C live poll -> journal (0x37),
	//  params+0xF0 = 1. TriggerGlobal 0x67 seq on
	//  params+0x5C/+0x60/+0x64 (gated); TriggerScript
	//  (0x4A,0xE8) seq on params+0x48/+0x4C (gated),
	//  +0x50 when params+0x10C zero (gated), +0x54 (gated),
	//  +0x58 when slot18 zero (gated), +0x5C/+0x60/+0x64
	//  (gated). Vol groups: D->0 poll, Cache[0x5F0] float
	//  ->1 direct, B->2, C->3. Journals (0x2F)/(0x30)
	//  clearing params+0xD0/+0xD4; journals (0x1E)..(0x27)
	//  seeding params+0x8C..+0xB0 = 1/0 alternating;
	//  journals (9)/(8), params+0x38/+0x34 = 0. Journaled
	//  Cache (0xD6), TriggerScript (0x50,0xE1,{slot20word,
	//  0}) on Cache[0x3D8] elem[71] (gated); Stop +
	//  Deallocate global streamed sound. Struct scan B
	//  (slot22) and entity sweep B (slot23) as A. Slot17
	//  zero: journals (0x2A)/(0x2B), params+0xBC/+0xC0 = 0.
	//  Slot18 zero: journal (0x30), params+0xD4 = 0.
	//  Slot19 zero: journal (0x2C), params+0xC4 = 0.
	//  SendScript -15 (zero args) to Common[0x84] params
	//  [0x70]. Ends with DecreaseStateMessageCount.
	static void State_4BC9C0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		uint32_t* parameters = node->m_Parameters;
		int* slots = &thread->CurrentLocalSlot(0);
		auto paramNode = [&](int byteOffset) -> Node*
		{
			return (Node*)(uintptr_t)parameters[byteOffset / sizeof(uint32_t)];
		};
		auto gatedOut = [&]() -> bool
		{
			return thread->HasCallStackRef();
		};
		auto structScan = [&](int indexOffset)
		{
			const int elem403 = ListElemSizeDwords(403);
			const int elem336 = ListElemSizeDwords(336);
			for (;;)
			{
				Node* chain254 = ParamNode(CacheScriptNode, 0x254);
				Node* chain40 = ParamNode(chain254, 0x40);
				uint32_t listWord = chain40 && chain40->m_Parameters
					? chain40->m_Parameters[0x14 / sizeof(uint32_t)] : 0;
				if (chain40)
					chain40->_86B4B0(4);
				slots = &thread->CurrentLocalSlot(0);
				slots[indexOffset / sizeof(uint32_t)] += 1;
				char* outerBuf = RawListBuffer((const void*)(uintptr_t)listWord);
				const void* outerSlot = (outerBuf && elem403 > 0)
					? *(void**)(outerBuf + (size_t)elem403 * 3 * 8) : nullptr;
				const int count = RawListCount(outerSlot, elem336);
				if (slots[indexOffset / sizeof(uint32_t)] >= count)
					break;
				GenericResDelete((uint32_t&)slots[1]);
				char* innerBuf = RawListBuffer(outerSlot);
				if (innerBuf && elem336 > 0)
				{
					const uint32_t* elemWords = (const uint32_t*)(innerBuf + (size_t)elem336 * (size_t)slots[indexOffset / sizeof(uint32_t)] * 4);
					GenericResCloneWords(elemWords, (uint32_t&)slots[1]);
					uint32_t* structBuf = (uint32_t*)(uintptr_t)slots[1];
					uint32_t word0 = structBuf ? structBuf[0] : 0;
					slots[0x8 / sizeof(uint32_t)] = (int)word0;
					if (word0 != 0)
					{
						uint32_t propWord = 0;
						PollWord_86A6A0((Node*)(uintptr_t)word0, 0x62D, propWord);
						if (Node* triggerNode = (Node*)(uintptr_t)propWord)
							triggerNode->TriggerGlobalScript(0x140, nullptr);
					}
				}
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					break;
			}
		};
		auto entitySweep = [&](int indexOffset)
		{
			for (;;)
			{
				node->_86B4B0(0x46);
				slots = &thread->CurrentLocalSlot(0);
				slots[indexOffset / sizeof(uint32_t)] += 1;
				const int elem65 = ListElemSizeDwords(65);
				const void* storage = (const void*)(uintptr_t)parameters[0x12C / sizeof(uint32_t)];
				const int count = RawListCount(storage, elem65);
				if (slots[indexOffset / sizeof(uint32_t)] >= count)
					break;
				Node* elem = RawListElemNode(storage, slots[indexOffset / sizeof(uint32_t)], elem65);
				slots[0x10 / sizeof(uint32_t)] = (int)(uintptr_t)elem;
				if (!elem)
					continue;
				uint32_t propWord = 0;
				PollWord_86A6A0(elem, 0x62D, propWord);
				if (Node* triggerNode = (Node*)(uintptr_t)propWord)
					triggerNode->TriggerGlobalScript(0x140, nullptr);
				slots = &thread->CurrentLocalSlot(0);
				if (gatedOut())
					break;
			}
		};
		auto pushSlot20 = [&](uint32_t valueWord)
		{
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			uint32_t listWord = (uint32_t)slots[0x50 / sizeof(uint32_t)];
			int* pp[2] = { (int*)(uintptr_t)valueWord, (int*)&listWord };
			if (listType)
				listType->PerformOperation(9, pp);
		};
		auto field60Word = [&](Node* emitter) -> uint32_t
		{
			return emitter ? *(const uint32_t*)((const char*)emitter + 0x60) : 0;
		};

		node->_86B4B0(0x44);
		parameters[0x124 / sizeof(uint32_t)] = 1;
		for (int k = 0; k < 2; ++k)
		{
			Node* emitter = paramNode(0x70 + k * 4);
			uint32_t pollWord = 0;
			PollWord_86A6A0(emitter, 0x1F2, pollWord);
			if (pollWord == 0)
				continue;
			Node* fieldNode = (Node*)(uintptr_t)field60Word(emitter);
			if (!fieldNode)
				continue;
			uint32_t pollE2 = 0;
			PollWord_86A6A0(fieldNode, 0xE2, pollE2);
			if (pollE2 == 0)
				continue;
			if (emitter)
				emitter->TriggerGlobalScript(0x7E, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		slots[0x34 / sizeof(uint32_t)] = -1;
		GenericResDelete((uint32_t&)slots[1]);
		GenericResReturnNew((uint32_t&)slots[1]);
		structScan(0x34);
		if (gatedOut())
			goto DECREASE;
		slots[0x38 / sizeof(uint32_t)] = -1;
		entitySweep(0x38);
		if (gatedOut())
			goto DECREASE;

		slots[0x40 / sizeof(uint32_t)] = -1;
		for (;;)
		{
			Node* cache2A8 = ParamNode(CacheScriptNode, 0x2A8);
			uint32_t listWord = cache2A8 && cache2A8->m_Parameters
				? cache2A8->m_Parameters[0x4 / sizeof(uint32_t)] : 0;
			if (cache2A8)
				cache2A8->_86B4B0(0);
			slots = &thread->CurrentLocalSlot(0);
			slots[0x40 / sizeof(uint32_t)] += 1;
			const int elem65 = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)listWord;
			const int count = RawListCount(storage, elem65);
			if (slots[0x40 / sizeof(uint32_t)] >= count)
				break;
			Node* elem = RawListElemNode(storage, slots[0x40 / sizeof(uint32_t)], elem65);
			slots[0x3C / sizeof(uint32_t)] = (int)(uintptr_t)elem;
			if (elem)
				elem->TriggerGlobalScript(0x7E, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;
		}

		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* target = ParamNode(common84, 0x70);
			SendScript_869E60(target, -16, nullptr);
		}
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;

		node->_86B4B0(0x41);
		parameters[0x118 / sizeof(uint32_t)] = 0;
		if (parameters[0x10C / sizeof(uint32_t)] == 0)
		{
			for (int k = 0; k < 2; ++k)
			{
				Node* emitter = paramNode(0x50 + k * 4);
				uint32_t pollWord = 0;
				PollWord_86A6A0(emitter, 0x1F2, pollWord);
				if (pollWord == 0)
					continue;
				Node* fieldNode = (Node*)(uintptr_t)field60Word(emitter);
				if (!fieldNode)
					continue;
				const uint32_t flagsWord = *(const uint32_t*)((const char*)fieldNode + 0xA8);
				if (((flagsWord >> 17) & 1) != 0)
					continue;
				node->_86B4B0(0x41);
				parameters[0x118 / sizeof(uint32_t)] = field60Word(emitter);
			}
		}

		{
			const int flag17 = (parameters[0xBC / sizeof(uint32_t)] != 0 ||
			                    parameters[0xC0 / sizeof(uint32_t)] != 0)
				? ((slots[0] == 0 || parameters[0x10C / sizeof(uint32_t)] != 0) ? 0 : 1)
				: 0;
			slots[0x44 / sizeof(uint32_t)] = flag17;
			const int flag18 = (slots[0] == 1 &&
			                    *(const float*)&parameters[0xD4 / sizeof(uint32_t)] > 0.0f &&
			                    flag17 == 0 &&
			                    parameters[0x10C / sizeof(uint32_t)] == 0) ? 1 : 0;
			slots[0x48 / sizeof(uint32_t)] = flag18;
			const int flag19 = (flag17 != 0 ||
			                    (slots[0] == 1 && flag18 == 0 &&
			                     parameters[0xC4 / sizeof(uint32_t)] == 1 &&
			                     parameters[0x10C / sizeof(uint32_t)] == 0)) ? 1 : 0;
			slots[0x4C / sizeof(uint32_t)] = flag19;

			EntityListClear((uint32_t)slots[0x50 / sizeof(uint32_t)]);
			{
				Node* chain = ParamNode(CacheScriptNode, 0x254);
				Node* target = ParamNode(chain, 0x64);
				SendScript_869E60(target, -3, nullptr);
			}
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;

			if (slots[0] != 0)
			{
				slots[0x54 / sizeof(uint32_t)] = 2;
			}
			else
			{
				CacheScriptNode->_86B4B0(0x14D);
				CacheScriptNode->m_Parameters[0x5B4 / sizeof(uint32_t)] = (uint32_t)flag19;
			}

			if (slots[0x4C / sizeof(uint32_t)] != 0)
			{
				pushSlot20(field60Word(paramNode(0x48)));
			}
			else
			{
				if (Node* emitter = paramNode(0x48))
					emitter->TriggerGlobalScript(0x67, nullptr);
				if (gatedOut())
					goto DECREASE;
			}
			if (Node* emitter = paramNode(0x4C))
				emitter->TriggerGlobalScript(0x67, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;

			if (parameters[0x10C / sizeof(uint32_t)] == 0)
			{
				if (Node* emitter = paramNode(0x50))
					emitter->TriggerGlobalScript(0x67, nullptr);
				if (gatedOut())
					goto DECREASE;
			}
			else
			{
				pushSlot20(field60Word(paramNode(0x50)));
			}

			if (Node* emitter = paramNode(0x54))
				emitter->TriggerGlobalScript(0x67, nullptr);
			slots = &thread->CurrentLocalSlot(0);
			if (gatedOut())
				goto DECREASE;

			if (slots[0x48 / sizeof(uint32_t)] != 0)
			{
				pushSlot20(field60Word(paramNode(0x58)));
			}
			else
			{
				if (Node* emitter = paramNode(0x58))
					emitter->TriggerGlobalScript(0x67, nullptr);
				if (gatedOut())
					goto DECREASE;
			}
		}

		node->_86B4B0(0x37);
		parameters[0xF0 / sizeof(uint32_t)] = 0;
		if (CacheScriptNode->m_Parameters[0x5B0 / sizeof(uint32_t)] != 0)
		{
			uint32_t pollWord = 0;
			PollWord_86A6A0(paramNode(0x5C), 0x1F2, pollWord);
			if (pollWord != 0)
			{
				node->_86B4B0(0x37);
				parameters[0xF0 / sizeof(uint32_t)] = 1;
			}
		}
		for (int k = 0; k < 3; ++k)
		{
			if (Node* emitter = paramNode(0x5C + k * 4))
				emitter->TriggerGlobalScript(0x67, nullptr);
			if (gatedOut())
				goto DECREASE;
		}
		for (int k = 0; k < 2; ++k)
		{
			if (Node* emitter = paramNode(0x48 + k * 4))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;
		}
		if (parameters[0x10C / sizeof(uint32_t)] == 0)
		{
			if (Node* emitter = paramNode(0x50))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;
		}
		if (Node* emitter = paramNode(0x54))
			emitter->TriggerScript(0x4A, 0xE8, nullptr);
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;
		if (slots[0x48 / sizeof(uint32_t)] == 0)
		{
			if (Node* emitter = paramNode(0x58))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;
		}
		for (int k = 0; k < 3; ++k)
		{
			if (Node* emitter = paramNode(0x5C + k * 4))
				emitter->TriggerScript(0x4A, 0xE8, nullptr);
			if (gatedOut())
				goto DECREASE;
		}

		VolGroup(ParamNode(CacheScriptNode, 0x398), 0xD, 0, 1.0f);
		{
			const float direct = *(const float*)&CacheScriptNode->m_Parameters[0x5F0 / sizeof(uint32_t)];
			if (tBuiltin)
			{
				int buf[2] = {1, *(const int*)&direct};
				tBuiltin->SetVolModifierOnGroup(buf);
			}
		}
		VolGroup(ParamNode(CacheScriptNode, 0x398), 0xB, 2, 1.0f);
		VolGroup(ParamNode(CacheScriptNode, 0x398), 0xC, 3, 1.0f);

		node->_86B4B0(0x2F);
		node->_86B4B0(0x30);
		parameters[0xD0 / sizeof(uint32_t)] = 0;
		parameters[0xD4 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x1E);
		*(float*)&parameters[0x8C / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x1F);
		*(float*)&parameters[0x90 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x20);
		*(float*)&parameters[0x94 / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x21);
		*(float*)&parameters[0x98 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x22);
		*(float*)&parameters[0x9C / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x23);
		*(float*)&parameters[0xA0 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x24);
		*(float*)&parameters[0xA4 / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x25);
		*(float*)&parameters[0xA8 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(0x26);
		*(float*)&parameters[0xAC / sizeof(uint32_t)] = 1.0f;
		node->_86B4B0(0x27);
		*(float*)&parameters[0xB0 / sizeof(uint32_t)] = 0.0f;
		node->_86B4B0(9);
		parameters[0x38 / sizeof(uint32_t)] = 0;
		node->_86B4B0(8);
		parameters[0x34 / sizeof(uint32_t)] = 0;

		CacheScriptNode->_86B4B0(0xD6);
		{
			const int elemSize = ListElemSizeDwords(65);
			const void* storage = (const void*)(uintptr_t)CacheScriptNode->m_Parameters[0x3D8 / sizeof(uint32_t)];
			Node* elem71 = RawListElemNode(storage, 71, elemSize);
			uint32_t buf[2] = {(uint32_t)slots[0x50 / sizeof(uint32_t)], 0};
			if (elem71)
				elem71->TriggerScript(0x50, 0xE1, (const uint8_t*)buf);
		}
		slots = &thread->CurrentLocalSlot(0);
		if (gatedOut())
			goto DECREASE;
		{
			int buf[1] = {0};
			if (tBuiltin)
				tBuiltin->StopGlobalStreamedSound(buf);
			if (tBuiltin)
				tBuiltin->DeallocateGlobalStreamedSound(nullptr);
		}

		slots[0x58 / sizeof(uint32_t)] = -1;
		GenericResDelete((uint32_t&)slots[1]);
		GenericResReturnNew((uint32_t&)slots[1]);
		structScan(0x58);
		if (gatedOut())
			goto DECREASE;
		slots[0x5C / sizeof(uint32_t)] = -1;
		entitySweep(0x5C);
		if (gatedOut())
			goto DECREASE;

		if (slots[0x44 / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(0x2A);
			node->_86B4B0(0x2B);
			parameters[0xBC / sizeof(uint32_t)] = 0;
			parameters[0xC0 / sizeof(uint32_t)] = 0;
		}
		if (slots[0x48 / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(0x30);
			parameters[0xD4 / sizeof(uint32_t)] = 0;
		}
		if (slots[0x4C / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(0x2C);
			parameters[0xC4 / sizeof(uint32_t)] = 0;
		}
		{
			Node* common84 = ParamNode(CommonScriptNode, 0x84);
			Node* target = ParamNode(common84, 0x70);
			SendScript_869E60(target, -15, nullptr);
		}

	DECREASE:
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("camera_sound_ctrl", "Node", false, true);
		
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x16da, nullptr, 0);
		inst->AddMember(0x16db, nullptr, 0);
		inst->AddMember(0x16dc, nullptr, 0);
		inst->AddMember(0x16dd, nullptr, 0);
		inst->AddMember(0x16de, nullptr, 0);
		inst->AddMember(0x16df, nullptr, 0);
		inst->AddMember(0x16e0, nullptr, 0);
		inst->AddMember(0xbde, nullptr, 0);
		inst->AddMember(0xbdd, nullptr, 0);
		inst->AddMember(0x16e1, nullptr, 0);
		inst->AddMember(0x16e2, nullptr, 0);
		inst->AddMember(0x16e3, nullptr, 0);
		inst->AddMember(0xbdb, nullptr, 0);
		inst->AddMember(0x16e4, nullptr, 0);
		inst->AddMember(0xbdc, nullptr, 0);
		inst->AddMember(0x16e5, nullptr, 0);
		inst->AddMember(0xbec, nullptr, 0);
		inst->AddMember(0x621, nullptr, 0);
		inst->AddMember(0x16e6, nullptr, 0);
		inst->AddMember(0x16e7, nullptr, 0);
		inst->AddMember(0x16e8, (char*)"false", 0);
		inst->AddMember(0x16e9, (char*)"false", 0);
		inst->AddMember(0xc62, nullptr, 0);
		inst->AddMember(0x16ea, nullptr, 0);
		inst->AddMember(0x16eb, nullptr, 0);
		inst->AddMember(0x16ec, (char*)"10", 0);
		inst->AddMember(0x16ed, (char*)"0", 0);
		inst->AddMember(0x16ee, (char*)"0.000000", 0);
		inst->AddMember(0x965, (char*)"false", 0);
		inst->AddMember(0x16ef, (char*)"1.000000", 0);
		inst->AddMember(0x16f0, (char*)"0.000000", 0);
		inst->AddMember(0x16f1, (char*)"1.000000", 0);
		inst->AddMember(0x16f2, (char*)"0.000000", 0);
		inst->AddMember(0x16f3, (char*)"1.000000", 0);
		inst->AddMember(0x16f4, (char*)"0.000000", 0);
		inst->AddMember(0x16f5, (char*)"1.000000", 0);
		inst->AddMember(0x16f6, (char*)"0.000000", 0);
		inst->AddMember(0x16f7, (char*)"1.000000", 0);
		inst->AddMember(0x16f8, (char*)"0.000000", 0);
		inst->AddMember(0x16f9, (char*)"2", 0);
		inst->AddMember(0x16fa, (char*)"false", 0);
		inst->AddMember(0x16fb, (char*)"false", 0);
		inst->AddMember(0x16fc, (char*)"false", 0);
		inst->AddMember(0x15e4, (char*)"false", 0);
		inst->AddMember(0x16fd, (char*)"0.000000", 0);
		inst->AddMember(0x16fe, (char*)"1.000000", 0);
		inst->AddMember(0x16ff, (char*)"0", 0);
		inst->AddMember(0x1700, (char*)"0", 0);
		inst->AddMember(0xbd6, nullptr, 0);
		inst->AddMember(0x1701, nullptr, 0);
		inst->AddMember(0x1702, nullptr, 0);
		inst->AddMember(0x1703, (char*)"-1", 0);
		inst->AddMember(0x14c8, nullptr, 0);
		inst->AddMember(0x165b, nullptr, 0);
		inst->AddMember(0x1704, nullptr, 0);
		inst->AddMember(0x1705, nullptr, 0);
		inst->AddMember(0x1230, (char*)"false", 0);
		inst->AddMember(0x1231, nullptr, 0);
		inst->AddMember(0x1706, (char*)"true", 0);
		inst->AddMember(0x14f7, nullptr, 0);
		inst->AddMember(0x1707, (char*)"false", 0);
		inst->AddMember(0x1708, (char*)"false", 0);
		inst->AddMember(0x1709, (char*)"false", 0);
		inst->AddMember(0xd0c, (char*)"false", 0);
		inst->AddMember(0x170a, nullptr, 0);
		inst->AddMember(0x170b, (char*)"true", 0);
		inst->AddMember(0x170c, (char*)"false", 0);
		inst->AddMember(0x170d, (char*)"false", 0);
		inst->AddMember(0x170e, (char*)"false", 0);
		inst->AddMember(0x170f, nullptr, 0);
		//  Method/local registration in @0x4C76C0 (objdump-verified:
		//  *(inst+0x60) = @4B9E20; AddMethod pushes state/thread/id;
		//  AddLocal pushes (handler, type) with type globals
		//  A3CEB8=tINTEGER, A3CEC0=tNUMBER, A3CEC4=tTRUTH,
		//  A3CEE0=tEntity, A3B8A8=GlobalScriptsArray[65],
		//  A3BBA0=GlobalScriptsArray[255]); 0 is passed null.
		inst->SetField60(&Handler_4B9E20);
		inst->AddMethod(0xe4, &Handler_4C42F0, &State_4BA5D0);
		inst->AddMethod(0xe5, &Handler_4C42F0, &State_4BA590);
		inst->AddMethod(0x11e, &Handler_4B8FD0, &State_4C6D60);
		inst->AddMethod(0x126, &Handler_4C5900, &State_4C5370);
		inst->AddMethod(0x12e, &Handler_4C5900, &State_4C0920);
		inst->AddMethod(0x12f, &Handler_4C5900, &State_4C09E0);
		inst->AddMethod(0x132, &Handler_4C5900, &State_4C0A30);
		inst->AddMethod(0x134, &Handler_4C5900, &State_4C0A70);
		inst->AddMethod(0x135, &Handler_4C5900, &State_4C0B70);
		inst->AddMethod(0x13a, &Handler_4B9E20, &State_4B9EA0);
		inst->AddMethod(0x13b, &Handler_4B9E20, &State_4B9EE0);
		inst->AddMethod(0x13c, &Handler_4B9E20, &State_4B9F00);
		inst->AddMethod(0x171, &Handler_4C5900, &State_4C27E0);
		inst->AddMethod(0x17d, &Handler_4C5900, &State_4C4D20);
		inst->AddMethod(0x180, &Handler_4C5900, &State_4C0480);
		inst->AddMethod(0x1a0, &Handler_4C5900, &State_4C5BE0);
		inst->AddMethod(0x1c4, &Handler_4B9E20, &State_4BA450);
		inst->AddMethod(0x20d, &Handler_4C5900, &State_4C3500);
		inst->AddMethod(0x23b, &Handler_4C5900, &State_4C0FD0);
		inst->AddMethod(0x23d, &Handler_4C5900, &State_4C0570);
		inst->AddMethod(0x23e, &Handler_4C5900, &State_4BEEA0);
		inst->AddMethod(0x23f, &Handler_4C5900, &State_4BF920);
		inst->AddMethod(0x240, &Handler_4C5900, &State_4BF950);
		inst->AddMethod(0x241, &Handler_4C5900, &State_4C3680);
		inst->AddMethod(0x28c, &Handler_4C5900, &State_4C2DD0);
		inst->AddMethod(0x294, &Handler_4C5900, &State_4C2E10);
		inst->AddMethod(0x29c, &Handler_4C5900, &State_4C08E0);
		inst->AddMethod(0x2a7, &Handler_4C5900, &State_4C6830);
		inst->AddMethod(0x2a8, &Handler_4C5900, &State_4C3870);
		inst->AddMethod(0x30a, &Handler_4C5900, &State_4C0120);
		inst->AddMethod(0x350, &Handler_4C5900, &State_4C1D80);
		inst->AddMethod(0x355, &Handler_4C5900, &State_4BEAB0);
		inst->AddMethod(0x358, &Handler_4C5900, &State_4C22A0);
		inst->AddMethod(0x37f, &Handler_4C5900, &State_4C52F0);
		inst->AddMethod(0x380, &Handler_4C5900, &State_4C5D10);
		inst->AddMethod(0x381, &Handler_4C5900, &State_4C5330);
		inst->AddMethod(0x382, &Handler_4C5900, &State_4BF230);
		inst->AddMethod(0x383, &Handler_4C5900, &State_4C0C20);
		inst->AddMethod(0x384, &Handler_4BA960, &State_4BB8C0);
		inst->AddMethod(0x385, &Handler_4C5900, &State_4BEFF0);
		inst->AddMethod(0x386, &Handler_4C5900, &State_4BF110);
		inst->AddMethod(0x387, &Handler_4C5900, &State_4C0900);
		inst->AddMethod(0x393, &Handler_4C5900, &State_4C33B0);
		inst->AddMethod(0x397, &Handler_4C5900, &State_4C60F0);
		inst->AddMethod(0x3a3, &Handler_4C5900, &State_4BD820);
		inst->AddMethod(0x3ac, &Handler_4C5900, &State_4BC9C0);
		inst->AddMethod(0x3ad, &Handler_4C5900, &State_4BE0A0);
		inst->AddMethod(0x3c5, &Handler_4C5900, &State_4C1650);
		inst->AddMethod(0x3d1, &Handler_4C5900, &State_4C2E50);
		inst->AddMethod(0x402, &Handler_4C5900, &State_4C3430);
		inst->AddMethod(0x430, &Handler_4C5900, &State_4C5E90);
		inst->AddMethod(0x431, &Handler_4C5900, &State_4C4BE0);
		inst->AddMethod(0x432, &Handler_4C5900, &State_4C4C80);
		inst->AddMethod(0x433, &Handler_4C5900, &State_4BF250);
		inst->AddMethod(0x441, &Handler_4C5900, &State_4C7690);
		inst->AddMethod(0x4a2, &Handler_4B9E20, &State_4BA4E0);
		inst->AddMethod(0x4a4, &Handler_4C5900, &State_4BC5D0);
		inst->AddMethod(0x4cd, &Handler_4C5900, &State_4C5E40);
		inst->AddMethod(0x53e, &Handler_4C5900, &State_4C0840);
		inst->AddMethod(0x56e, &Handler_4C5900, &State_4BB8F0);
		inst->AddMethod(0x570, &Handler_4C5900, &State_4BC380);
		inst->AddMethod(0x57c, &Handler_4C5900, &State_4BF270);
		inst->AddMethod(0x5c0, &Handler_4C5900, &State_4BFDB0);
		inst->AddMethod(0x5c1, &Handler_4C5900, &State_4BF870);
		inst->AddMethod(0x5ee, &Handler_4C5900, &State_4BF980);
		inst->AddMethod(0x613, &Handler_4C5900, &State_4BF670);
		inst->AddMethod(0x68b, &Handler_4C5900, &State_4C02D0);
		inst->AddMethod(0x68c, &Handler_4C5900, &State_4C26E0);
		inst->AddMethod(0x68d, &Handler_4C5900, &State_4C27B0);
		inst->AddMethod(0x68e, &Handler_4C5900, &State_4C3820);
		inst->AddLocal(&Handler_4B9E20, tINTEGER);
		inst->AddLocal(&Handler_4B8FD0, nullptr);
		inst->AddLocal(&Local_4C6D90, tEntity);
		inst->AddLocal(&Local_4C6D90, (DataType*)GlobalScriptsArray[255]);
		inst->AddLocal(&Local_4C6D90, tEntity);
		inst->AddLocal(&Local_4C6D90, tINTEGER);
		inst->AddLocal(&Local_4C6D90, tEntity);
		inst->AddLocal(&Local_4C6D90, tINTEGER);
		inst->AddLocal(&Local_4C6D90, tEntity);
		inst->AddLocal(&Local_4C6D90, tINTEGER);
		inst->AddLocal(&Local_4C5820, nullptr);
		inst->AddLocal(&Handler_4C42F0, tINTEGER);
		inst->AddLocal(&Handler_4C42F0, tTRUTH);
		inst->AddLocal(&Handler_4C42F0, tEntity);
		inst->AddLocal(&Handler_4C42F0, tEntity);
		inst->AddLocal(&Handler_4C42F0, tEntity);
		inst->AddLocal(&Local_4BA5F0, tTRUTH);
		inst->AddLocal(&Local_4BA5F0, tNUMBER);
		inst->AddLocal(&Local_4BA5F0, tNUMBER);
		inst->AddLocal(&Local_4BA5F0, tNUMBER);
		inst->AddLocal(&Handler_4BA960, tTRUTH);
		inst->AddLocal(&Handler_4BA960, tINTEGER);
		inst->AddLocal(&Handler_4BA960, tINTEGER);
		inst->AddLocal(&Handler_4BA960, tINTEGER);
		inst->AddLocal(&Handler_4BA960, tINTEGER);
		inst->AddLocal(&Handler_4BA960, tTRUTH);
		inst->AddLocal(&Handler_4BA960, tTRUTH);
		inst->AddLocal(&Handler_4BA960, tTRUTH);
		inst->AddLocal(&Handler_4BA960, tNUMBER);
		inst->AddLocal(&Handler_4BA960, tNUMBER);
		inst->AddLocal(&Handler_4BA960, tNUMBER);
		inst->AddLocal(&Handler_4BA960, tNUMBER);
		inst->AddLocal(&Handler_4BA960, tNUMBER);
		inst->AddLocal(&Handler_4BA960, tEntity);
		inst->AddLocal(&Handler_4BA960, tNUMBER);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, (DataType*)GlobalScriptsArray[255]);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, (DataType*)GlobalScriptsArray[65]);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tTRUTH);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tINTEGER);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tEntity);
		inst->AddLocal(&Handler_4C5900, tNUMBER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

camera_sound_ctrl::Create();
