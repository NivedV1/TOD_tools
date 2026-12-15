//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x65A900, Handler_65A320 @0x65A320, State_65A3A0 @0x65A3A0,
//    State_65A4A0 @0x65A4A0, Local_65A4B0 @0x65A4B0 (unregistered
//    apply helper, objdump), State_65A7E0 @0x65A7E0,
//    State_65A880 @0x65A880, Local_659F10 @0x659F10 (helper from the
//    neighbouring default_* cluster, objdump), Local_659F90 @0x659F90
//    (same cluster, objdump).
//
//  Default fullscreen GFX effect node: thirteen float/string
//  members (vignette/noise parameters) and four methods sharing
//  Handler_65A320. Method 0x13B (State_65A7E0) first rebuilds the
//  Cache vignette/noise texture lists (Local_659F90), then applies
//  this node's parameters to the Cache params+0x29C effect node
//  (Local_65A4B0) and copies this node's world orientation plus
//  params+0x34/38/3C words onto the Cache params+0x2A0 node
//  (Local_659F10). Method 0x1D6 (State_65A880) is the same apply
//  without the list rebuild. Method 0x13C (State_65A3A0) refreshes
//  the Cache texture lists stored via GlobalScriptsArray[240]
//  properties 0x141/0x142. Method 0x1E7 is a bare decrease tail.
class default_GFX : public Scriptbaked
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

	//  Purpose: read one parameters word at a byte offset
	//  (null-guarded; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: poll one script-entity property word
	//  (@0x86A6A0 GetScriptEntityPropertyValue) and return it
	//  (zeroed first; Trigger_Activate_Objective
	//  PollWord_86A6A0 precedent).
	static uint32_t PollWord_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return word;
	}

	//  Purpose: element-size word of the list(entity) type
	//  ([GlobalScriptsArray[65] @A3B8A8 + 0x24]); 1 when the
	//  type is missing (port guard; native dereferences).
	static int32_t List65ElemSize()
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 1;
	}

	//  Purpose: element word of a list(entity) at index, as
	//  native reads it inline: buffer = *(*(listWord+4)+4),
	//  element = *(buffer + (scale*index)*4). Null chain
	//  links return 0 (port guard; native dereferences).
	static uint32_t EntityListElem65(const uint32_t listWord, const int32_t index)
	{
		if (!listWord)
			return 0;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return 0;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return 0;
		const int32_t scale = List65ElemSize();
		return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
	}

	//  Purpose: run a list(entity) PerformOperation
	//  (vtable+0x44) on GlobalScriptsArray[65] with the repo
	//  pointer-array convention (element word first, then
	//  &listWord cell), matching the native two-word buffer
	//  {elem, listWord} (barrel_respawn_manager op9
	//  precedent). wordCell is a caller-owned copy.
	static void EntityListOp65(const int op, const uint32_t elemWord, uint32_t& wordCell)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return;
		int* buf[2] = {(int*)(intptr_t)elemWord, (int*)&wordCell};
		listType->PerformOperation(op, buf);
	}

	//  Purpose: clear a list(entity) word via PerformOperation
	//  (3) with the repo &word convention (camera_sound_ctrl
	//  EntityListClear precedent).
	static void EntityListClear65(const uint32_t listWord)
	{
		if (!listWord)
			return;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return;
		uint32_t word = listWord;
		int* pp[1] = {(int*)&word};
		listType->PerformOperation(3, pp);
	}

	//  GFXEffect texture setters on the target node (asm shims
	//  to the repo GFXEffect methods, mangled names from
	//  GFXEffect.cpp.o; GFXEffect.h is not included in this TU;
	//  master_control_realtime_input_ctrl precedent). Called
	//  on the target node cast to this class, as native passes
	//  the node pointer as GFXEffect this.
	void SetVignetteTexture_8E3070(const char* texturepath)
		asm("_ZN9GFXEffect18SetVignetteTextureEPKc");
	void SetNoiseTexture_8E3140(const char* texturepath)
		asm("_ZN9GFXEffect15SetNoiseTextureEPKc");

	//  Purpose: tiny GFXEffect float setters @0x659E20/@0x659E40/
	//  @0x659E60/@0x659EB0/@0x659ED0/@0x659EF0 (objdump): each
	//  or's 8 into the byte at [this+0x14] and stores the float
	//  at its field offset (0x64 saturation, 0x68 light
	//  bleeding, 0x6C vignette intensity, 0x80 vignette shape,
	//  0x84 vignette size, 0x90 noise intensity). Inlined here
	//  as raw stores on the target node, which is the same
	//  object native passes as GFXEffect this.
	static void GfxSetFloatField(Node* target, const int byteOffset, const float value)
	{
		if (!target)
			return;
		((uint8_t*)target)[0x14] |= 8;
		*(float*)((char*)target + byteOffset) = value;
	}

	//  Purpose: GFXEffect vignette colour setter @0x659E80
	//  (objdump): or's 8 into the byte at [this+0x14] and
	//  copies the 4-float colour to [this+0x70].
	static void GfxSetVignetteColor(Node* target, const float color[4])
	{
		if (!target)
			return;
		((uint8_t*)target)[0x14] |= 8;
		float* const dst = (float*)((char*)target + 0x70);
		dst[0] = color[0];
		dst[1] = color[1];
		dst[2] = color[2];
		dst[3] = color[3];
	}

	//  Purpose: park thread handler @0x65A320 (field_60; thread
	//  handler for all four methods and the registered local,
	//  objdump): state 0 does AdjustStackSize(1) (@48E6A0) then
	//  parks; states 1/2 pop via PopFromStackAndSetCurrent(2)
	//  (@48E8F0) when a saved callstack ref exists (-1 ->
	//  release: stack size -= 1 then PopFromCallstack
	//  @48E470, 1 -> plain return, anything else -> park); with
	//  no saved ref states 1/2 park directly; any other state
	//  releases the same way. Park epilogue: state 1, Sleeping
	//  set / SleepRealTime clear, GetSceneTime (@48CD00,
	//  unconditional: the guard bit was just cleared) and
	//  sleep deadline -1.
	static void Handler_65A320(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch ((int)thread->GetCurrentStackElement()->m_Current)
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

	//  Purpose: paired state for method 0x13C (@0x65A3A0,
	//  objdump): refreshes the Cache vignette/noise texture
	//  lists. For Cache params+0x584 (journal 0x141 on the
	//  Cache node) and Cache params+0x588 (journal 0x142):
	//  filter the list under CommonScriptNode
	//  (FilterListPairEraseTaggedForUnload @62F310, pair
	//  {0, listWord}), store the clone via
	//  Scriptbaked::AddProperty (@489EA0 on
	//  GlobalScriptsArray[240] @A3BB64, node = CacheScriptNode,
	//  id 0x141/0x142), then delete the temp list word
	//  (list65 Delete @8718D0). A saved callstack ref after the
	//  first block exits to the Decrease tail. Ends with
	//  DecreaseStateMessageCount. CurrentScriptNode is left
	//  as native (CommonScriptNode).
	static void State_65A3A0(ScriptThread* thread, void*)
	{
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Scriptbaked* const script240 = (Scriptbaked*)GlobalScriptsArray[240];

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x141);
		{
			uint32_t pair[2] = {0, ParamWord(CacheScriptNode, 0x584)};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			uint32_t filtered = pair[0];
			if (script240)
				script240->AddProperty(CacheScriptNode, 0x141, (const int*)&filtered);
			if (list65)
				list65->Delete((char*)&filtered);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x142);
		{
			uint32_t pair[2] = {0, ParamWord(CacheScriptNode, 0x588)};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			uint32_t filtered = pair[0];
			if (script240)
				script240->AddProperty(CacheScriptNode, 0x142, (const int*)&filtered);
			if (list65)
				list65->Delete((char*)&filtered);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@0x65A4A0,
	//  objdump): bare DecreaseStateMessageCount tail.
	//  Verified faithful: native @0x65a4a0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_65A4A0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: texture-list rebuild helper @0x659F90 (cdecl
	//  (thread, 0); called by State_65A7E0, objdump): clears
	//  and reseeds the Cache params+0x584 vignette list and
	//  the Cache params+0x588 noise list. Per list: journal
	//  0x141/0x142 on the Cache node, clear the list (op3),
	//  journal again, push a null entry (op9 {0, list}); then
	//  for each texture name (VignetteTexture01..04 /
	//  NoiseTexture01..04): journal on the Cache node,
	//  FindNode_Impl (@88EB60) on the entry CurrentScriptNode,
	//  push the found node onto the list (op9), bail on a
	//  saved callstack ref (last entry falls through). The
	//  Cache list word is re-read before every journal/push,
	//  as native.
	static void Local_659F90(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !thread)
			return;

		static const char* const vignetteNames[4] = {
			"VignetteTexture01", "VignetteTexture02",
			"VignetteTexture03", "VignetteTexture04"};
		static const char* const noiseNames[4] = {
			"NoiseTexture01", "NoiseTexture02",
			"NoiseTexture03", "NoiseTexture04"};

		//  Vignette list (Cache params+0x584, journal 0x141).
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x141);
		EntityListClear65(ParamWord(CacheScriptNode, 0x584));
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x141);
		{
			uint32_t listWord = ParamWord(CacheScriptNode, 0x584);
			EntityListOp65(9, 0, listWord);
		}
		for (int i = 0; i < 4; ++i)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x141);
			int ga[2] = {0, (int)(uintptr_t)vignetteNames[i]};
			node->FindNode_Impl(ga);
			uint32_t listWord = ParamWord(CacheScriptNode, 0x584);
			EntityListOp65(9, (uint32_t)ga[0], listWord);
			if (thread->HasCallStackRef())
				return;
		}

		//  Noise list (Cache params+0x588, journal 0x142).
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x142);
		EntityListClear65(ParamWord(CacheScriptNode, 0x588));
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0x142);
		{
			uint32_t listWord = ParamWord(CacheScriptNode, 0x588);
			EntityListOp65(9, 0, listWord);
		}
		for (int i = 0; i < 4; ++i)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x142);
			int ga[2] = {0, (int)(uintptr_t)noiseNames[i]};
			node->FindNode_Impl(ga);
			uint32_t listWord = ParamWord(CacheScriptNode, 0x588);
			EntityListOp65(9, (uint32_t)ga[0], listWord);
			if (i != 3 && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: orient-copy helper @0x659F10 (cdecl
	//  (thread, &buf); called by State_65A7E0/State_65A880
	//  with buf[0] = the target node word, objdump): copies
	//  this node's world orientation (@88CAE0 GetWorldOrient)
	//  onto *buf via SetWorldOrient (@88E660); then, with no
	//  saved callstack ref, stores this node's params+0x34/
	//  0x38/0x3C words into raw target fields +0x1A0/+0x1A4/
	//  +0x1A8. A null *buf word returns immediately, as native.
	static void Local_659F10(ScriptThread* thread, uint32_t* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf || *buf == 0)
			return;
		Node* target = (Node*)(uintptr_t)*buf;

		int orientBuf[4] = {0, 0, 0, 0};
		node->GetWorldOrient(orientBuf);
		{
			Orientation orient{};
			std::memcpy(&orient, orientBuf, sizeof(orientBuf));
			target->SetWorldOrient(orient);
		}

		//  Native gates the raw stores on the thread's
		//  [thread+0x3C] saved-callstack word (non-zero skips).
		if (thread && thread->HasCallStackRef())
			return;
		uint32_t* parameters = node->m_Parameters;
		*(uint32_t*)((char*)target + 0x1a0) = parameters[0x34 / sizeof(uint32_t)];
		*(uint32_t*)((char*)target + 0x1a4) = parameters[0x38 / sizeof(uint32_t)];
		*(uint32_t*)((char*)target + 0x1a8) = parameters[0x3c / sizeof(uint32_t)];
	}

	//  Purpose: apply helper @0x65A4B0 (cdecl (thread, &buf);
	//  unregistered, called by State_65A7E0/State_65A880 with
	//  buf = {targetNodeWord, vigTexIndex, noiseTexIndex},
	//  objdump): returns immediately when *buf is null.
	//  Otherwise mirrors this node's parameters onto the
	//  target GFX effect node, in native order:
	//  AddScriptProperty(0, params+0x04 float) (@869EA0) +
	//  CallPropertySetter(0x15D, same) (@86A6C0);
	//  AddScriptProperty(1, params+0x08) + SetSaturation
	//  (@659E20, field +0x64, params+0x08 value);
	//  AddScriptProperty(2, params+0x0C) + SetLightBleeding
	//  (@659E40, +0x68, params+0x0C value);
	//  CallPropertySetter(0x11CC, params+0x10) +
	//  SetVignetteIntensity (@659E60, +0x6C);
	//  CallPropertySetter(0x11CD, {params+0x14,0x18,0x1C,0}) +
	//  SetVignetteColor (@659E80, +0x70);
	//  CallPropertySetter(0x11CB, params+0x20) +
	//  SetVignetteShape (@659EB0, +0x80);
	//  AddScriptProperty(6, params+0x24) + SetVignetteSize
	//  (@659ED0, +0x84);
	//  texture slot 7: with buf[1] != 0, AddScriptProperty(7,
	//  buf[1]) and set the vignette texture to the Cache
	//  params+0x584-list element at buf[1]'s property 0x46
	//  string (@8E3070, after journal 0x141 on Cache and a
	//  poll/store round-trip @86A6A0/@86BB80); with buf[1] ==
	//  0, AddScriptProperty(7, 0) and set "" (@9B3356);
	//  AddScriptProperty(8, params+0x2C) + SetNoiseIntensity
	//  (@659EF0, +0x90); texture slot 9 symmetric with
	//  Cache params+0x588 / journal 0x142 / buf[2] /
	//  SetNoiseTexture (@8E3140).
	static void Local_65A4B0(ScriptThread*, uint32_t* buf)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf || *buf == 0)
			return;
		uint32_t* parameters = node->m_Parameters;
		Node* target = (Node*)(uintptr_t)*buf;

		auto addFloat = [&](const uint32_t propertyIndex, const int byteOffset) {
			const float value = *(const float*)&parameters[byteOffset / sizeof(uint32_t)];
			const uint32_t word = *(const uint32_t*)&value;
			if (target->m_ScriptEntity && target->m_ScriptEntity->Script)
				target->AddScriptProperty(propertyIndex, &word);
			return value;
		};

		//  Saturation arm: property 0 + setter 0x15D, then
		//  property 1 (params+0x08) precedes the saturation
		//  field store with the params+0x08 value (@659E20).
		{
			const float value = addFloat(0, 0x04);
			target->CallPropertySetter(0x15d, &value);
		}
		{
			const float value = addFloat(1, 0x08);
			GfxSetFloatField(target, 0x64, value);
		}
		//  Light-bleeding arm: property 2 (params+0x0C)
		//  precedes the field store with the params+0x0C
		//  value (@659E40).
		{
			const float value = addFloat(2, 0x0c);
			GfxSetFloatField(target, 0x68, value);
		}
		//  Vignette intensity arm.
		{
			const float value = *(const float*)&parameters[0x10 / sizeof(uint32_t)];
			target->CallPropertySetter(0x11cc, &value);
			GfxSetFloatField(target, 0x6c, value);
		}
		//  Vignette colour arm.
		{
			float color[4] = {
				*(const float*)&parameters[0x14 / sizeof(uint32_t)],
				*(const float*)&parameters[0x18 / sizeof(uint32_t)],
				*(const float*)&parameters[0x1c / sizeof(uint32_t)],
				0.0f};
			target->CallPropertySetter(0x11cd, color);
			GfxSetVignetteColor(target, color);
		}
		//  Vignette shape arm.
		{
			const float value = *(const float*)&parameters[0x20 / sizeof(uint32_t)];
			target->CallPropertySetter(0x11cb, &value);
			GfxSetFloatField(target, 0x80, value);
		}
		//  Vignette size arm.
		{
			const float value = addFloat(6, 0x24);
			GfxSetFloatField(target, 0x84, value);
		}

		//  Vignette texture slot (property 7).
		if (buf[1] != 0)
		{
			const uint32_t indexWord = buf[1];
			if (target->m_ScriptEntity && target->m_ScriptEntity->Script)
				target->AddScriptProperty(7, &indexWord);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x141);
			Node* elem = (Node*)(uintptr_t)EntityListElem65(
				ParamWord(CacheScriptNode, 0x584), (int32_t)indexWord);
			uint32_t nameWord = PollWord_86A6A0(elem, 0x46);
			if (elem)
				elem->_86BB80(0x46, &nameWord);
			((default_GFX*)(void*)target)->SetVignetteTexture_8E3070(
				(const char*)(uintptr_t)nameWord);
		}
		else
		{
			const uint32_t zero = 0;
			if (target->m_ScriptEntity && target->m_ScriptEntity->Script)
				target->AddScriptProperty(7, &zero);
			((default_GFX*)(void*)target)->SetVignetteTexture_8E3070("");
		}

		//  Noise intensity arm.
		{
			const float value = addFloat(8, 0x2c);
			GfxSetFloatField(target, 0x90, value);
		}

		//  Noise texture slot (property 9).
		if (buf[2] != 0)
		{
			const uint32_t indexWord = buf[2];
			if (target->m_ScriptEntity && target->m_ScriptEntity->Script)
				target->AddScriptProperty(9, &indexWord);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x142);
			Node* elem = (Node*)(uintptr_t)EntityListElem65(
				ParamWord(CacheScriptNode, 0x588), (int32_t)indexWord);
			uint32_t nameWord = PollWord_86A6A0(elem, 0x46);
			if (elem)
				elem->_86BB80(0x46, &nameWord);
			((default_GFX*)(void*)target)->SetNoiseTexture_8E3140(
				(const char*)(uintptr_t)nameWord);
		}
		else
		{
			const uint32_t zero = 0;
			if (target->m_ScriptEntity && target->m_ScriptEntity->Script)
				target->AddScriptProperty(9, &zero);
			((default_GFX*)(void*)target)->SetNoiseTexture_8E3140("");
		}
	}

	//  Purpose: paired state for method 0x13B (@0x65A7E0,
	//  objdump): rebuilds the Cache texture lists via
	//  Local_659F90(thread, 0); a saved callstack ref exits to
	//  the Decrease tail. Then applies this node's parameters
	//  to the Cache params+0x29C node via Local_65A4B0 with
	//  buf {cache29C, params+0x28, params+0x30}; a saved ref
	//  exits. Then copies this node's world orientation and
	//  params+0x34/38/3C onto the Cache params+0x2A0 node via
	//  Local_659F10 with buf {cache2A0}. Ends with
	//  DecreaseStateMessageCount.
	static void State_65A7E0(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		Local_659F90(thread, 0);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			uint32_t buf[3] = {
				ParamWord(CacheScriptNode, 0x29c),
				parameters[0x28 / sizeof(uint32_t)],
				parameters[0x30 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = node;
			Local_65A4B0(thread, buf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			uint32_t buf[1] = {ParamWord(CacheScriptNode, 0x2a0)};
			ScriptThread::CurrentScriptNode = node;
			Local_659F10(thread, buf);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D6 (@0x65A880,
	//  objdump): applies this node's parameters to the Cache
	//  params+0x29C node via Local_65A4B0 with buf {cache29C,
	//  params+0x28, params+0x30}; then, with no saved
	//  callstack ref, copies this node's world orientation
	//  and params+0x34/38/3C onto the Cache params+0x2A0 node
	//  via Local_659F10 with buf {cache2A0}. Ends with
	//  DecreaseStateMessageCount.
	static void State_65A880(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			if (thread)
				thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* parameters = node->m_Parameters;

		{
			uint32_t buf[3] = {
				ParamWord(CacheScriptNode, 0x29c),
				parameters[0x28 / sizeof(uint32_t)],
				parameters[0x30 / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = node;
			Local_65A4B0(thread, buf);
		}
		if (!thread->HasCallStackRef())
		{
			uint32_t buf[1] = {ParamWord(CacheScriptNode, 0x2a0)};
			ScriptThread::CurrentScriptNode = node;
			Local_659F10(thread, buf);
		}

		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("default_GFX", "Node", false, false);
		inst->AddMember(0x11c8, (char*)"1.000000", 0);
		inst->AddMember(0x11c9, (char*)"1.000000", 0);
		inst->AddMember(0x11ca, (char*)"0.000000", 0);
		inst->AddMember(0x11cc, (char*)"0.000000", 0);
		inst->AddMember(0x11cd, nullptr, 0);
		inst->AddMember(0x11cb, (char*)"2.000000", 0);
		inst->AddMember(0x11ce, (char*)"0.200000", 0);
		inst->AddMember(0x11cf, (char*)"0", 0);
		inst->AddMember(0x11d0, (char*)"0.000000", 0);
		inst->AddMember(0x11d1, (char*)"0", 0);
		inst->AddMember(0x1352, (char*)"1.000000", 0);
		inst->AddMember(0x1353, (char*)"0.500000", 0);
		inst->AddMember(0x1354, (char*)"0.500000", 0);
		inst->SetField60(&Handler_65A320);
		inst->AddMethod(0x13b, &Handler_65A320, &State_65A7E0);
		inst->AddMethod(0x13c, &Handler_65A320, &State_65A3A0);
		inst->AddMethod(0x1d6, &Handler_65A320, &State_65A880);
		inst->AddMethod(0x1e7, &Handler_65A320, &State_65A4A0);
		inst->AddLocal(&Handler_65A320, tEntity);
		inst->CalculateSize();
		return inst;
	};
};

default_GFX::Create();
