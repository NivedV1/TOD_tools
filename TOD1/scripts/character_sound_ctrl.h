class character_sound_ctrl : public Scriptbaked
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
	static float ParamFloat(Node* node, int byteOffset)
	{
		const uint32_t bits = ParamWord(node, byteOffset);
		float value;
		std::memcpy(&value, &bits, sizeof(value));
		return value;
	}
	static uint32_t ArgWord(void* args) { return args ? *reinterpret_cast<const uint32_t*>(args) : 0; }
	static void SendScript_869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	static void PollWord_86A6A0(Node* node, int propertyId, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	static void PollFloat_86A6A0(Node* node, int propertyId, float& out)
	{
		out = 0.0f;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&out);
	}
	//  Purpose: list(entity) (GlobalScriptsArray[65]) element
	//  reads/counts over the port ListStorage (vector<char>
	//  storage; camera_sound_ctrl RawList precedent). Element
	//  size in dwords comes from the type word at +0x24.
	static int ListElemSize65()
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		return listType ? *(const int*)((const char*)listType + 0x24) : 0;
	}
	static const std::vector<char>* RawList65(const uint32_t listWord)
	{
		if (!listWord || listWord < 0x1000000)
			return nullptr;
		return (const std::vector<char>*)(uintptr_t)listWord;
	}
	static uint32_t ListElemWord(const uint32_t listWord, const int index)
	{
		const std::vector<char>* const list = RawList65(listWord);
		const int elemSize = ListElemSize65();
		if (!list || elemSize <= 0 || index < 0)
			return 0;
		const size_t stride = (size_t)elemSize * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}
	static int ListCountWord(const uint32_t listWord)
	{
		const std::vector<char>* const list = RawList65(listWord);
		const int elemSize = ListElemSize65();
		if (!list || elemSize <= 0)
			return 0;
		return (int)(list->size() / ((size_t)elemSize * 4));
	}
	static Node* ListElemNode(const uint32_t listWord, const int index)
	{
		return (Node*)(uintptr_t)ListElemWord(listWord, index);
	}

	//  Purpose: s_genericres slot (GlobalScriptsArray[255])
	//  operations used by Handler_5EB860 slot 9: ReturnNew
	//  (@0x87AE70) allocates the zeroed 2-word buffer, Delete
	//  (@0x87AE10) frees it (the port also zeroes the slot;
	//  the native frame is dead or reallocated), Clone
	//  (@0x87AD80) copies the two words into the slot buffer.
	static void GenericResDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}
	static void GenericResReturnNew(int& slot)
	{
		slot = (int)(uintptr_t)new uint32_t[2]();
	}
	static void GenericResCloneInto(int& slot, const uint32_t* srcWords)
	{
		if (!srcWords)
			return;
		uint32_t* buf = (uint32_t*)(uintptr_t)(uint32_t)slot;
		if (!buf)
		{
			buf = new uint32_t[2]();
			slot = (int)(uintptr_t)buf;
		}
		buf[0] = srcWords[0];
		buf[1] = srcWords[1];
	}

	//  Purpose: SoundEmitter float setters (@0x5EA6D0
	//  SetVolume, @0x5EA720 SetPitch, @0x5EA700 SetIsLooped,
	//  @0x4B8FB0 SetNoUpdatePos) reproduced as raw bitfield
	//  writes on the emitter node words at +0x78 (volume in
	//  bits 1..17, value*10000), +0x7C (pitch short,
	//  value*10000) and +0x74 (flags word bits 25/29)
	//  (camera_sound_ctrl SoundEmitterSetNoUpdatePos
	//  precedent; SoundEmitter.h is not included in this TU).
	static void EmitterSetVolume(Node* node, const float value)
	{
		if (!node)
			return;
		uint32_t* const word = reinterpret_cast<uint32_t*>((char*)node + 0x78);
		const uint32_t scaled = ((uint32_t)(int)(value * 10000.0f) << 1) & 0x1fffeu;
		*word = (*word & ~0x1fffeu) | scaled;
	}
	static void EmitterSetPitch(Node* node, const float value)
	{
		if (!node)
			return;
		*reinterpret_cast<short*>((char*)node + 0x7c) = (short)(int)(value * 10000.0f);
	}
	static void EmitterSetLooped(Node* node, const bool looped)
	{
		if (!node)
			return;
		uint32_t* const word = reinterpret_cast<uint32_t*>((char*)node + 0x74);
		const uint32_t mask = 0x2000000u;
		if (looped)
			*word |= mask;
		else
			*word &= ~mask;
	}
	static void EmitterSetNoUpdatePos(Node* node, const bool noUpdate)
	{
		if (!node)
			return;
		uint32_t* const word = reinterpret_cast<uint32_t*>((char*)node + 0x74);
		const uint32_t mask = 0x20000000u;
		if (noUpdate)
			*word |= mask;
		else
			*word &= ~mask;
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free
	//  leaf; character_animation_ctrl copy).
	static float Helper_465AA0(float x)
	{
		int sign = (x < 0.0f) ? -1 : 1;
		const float ax = (x < 0.0f) ? -x : x;
		if (ax > 210828720.0f)
			return 0.0f;
		const float scaled = ax * 0.31830987334251404f + 0.5f;
		const int q = (scaled == scaled) ? (int)scaled : (-2147483647 - 1);
		if (q & 1)
			sign = -sign;
		const float r = ax - (float)q * 3.1415927410125732f;
		if (r > -0.0001726334885461256f && r < 0.0001726334885461256f)
			return (float)sign * r;
		const float r2 = r * r;
		float p = r2 * 2.6019031338364584e-06f;
		p = p - 0.00019807417993433774f;
		p = p * r2;
		p = p + 0.008333025500178337f;
		p = p * r2;
		p = p - 0.16666656732559204f;
		p = p * r2;
		p = p + 1.0f;
		p = p * r;
		return (float)sign * p;
	}
	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2) via
	//  the sine leaf above (character_animation_ctrl copy).
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}
	//  Purpose: rotate quaternion q by -pi/2 about Y: the
	//  expanded Hamilton product q * (0, sin(-pi/2), 0,
	//  cos(-pi/2)) with cos/sin via Helper_4659A0/465AA0 at
	//  -1.5707964f ([0xBFC90FDB]; character_animation_ctrl
	//  State_511xxx precedent).
	static void RotateYQuat(const float q[4], float out[4])
	{
		const float c = Helper_4659A0(-1.5707963705062866f);
		const float s = Helper_465AA0(-1.5707963705062866f);
		out[0] = q[0] * c - q[2] * s;
		out[1] = q[3] * s + q[1] * c;
		out[2] = q[2] * c + s * q[0];
		out[3] = q[3] * c - q[1] * s;
	}
	//  Purpose: shared positional-sound trigger block used by
	//  Handler_5EB860 modes 0x8/0xB/0x2A and State_5EDF40:
	//  world pos (@0x88CA80) of posSrc and world orient
	//  (@0x88CAE0) of orientSrc are read; a dead GetOrient
	//  (@0x483680) read on this node runs natively with its
	//  buffer unused by the rotation products; the world
	//  orient is rotated by -pi/2 about Y (RotateYQuat) and
	//  TriggerGlobalScript(0xF6, {pos.xyz, quat}) fires on
	//  target (@0x86A340).
	static void TriggerPosQuat_F6(Node* target, Node* posSrc, Node* orientSrc, Node* node)
	{
		float pos[3] = { 0.0f, 0.0f, 0.0f };
		if (posSrc)
		{
			Vector4f wp;
			wp.x = 0.0f;
			wp.y = 0.0f;
			wp.z = 0.0f;
			wp.a = 0.0f;
			posSrc->GetWorldPos(wp);
			pos[0] = wp.x;
			pos[1] = wp.y;
			pos[2] = wp.z;
		}
		float wo[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		if (orientSrc)
			orientSrc->GetWorldOrient((int*)wo);
		if (node)
		{
			Orientation deadOrient{};
			node->GetOrient(deadOrient);
		}
		float rot[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
		RotateYQuat(wo, rot);
		float buf[7] = { pos[0], pos[1], pos[2], rot[0], rot[1], rot[2], rot[3] };
		if (target)
			target->TriggerGlobalScript(0xf6, buf);
	}

	//  Purpose: player-emitter discovery helper @0x5EA800
	//  (cdecl (thread, &found); called from Handler_5EB860
	//  state 0): marker 4 on this node; params[0x14] = 0;
	//  for each of "Player Sound Emitter 1".."5" (strings
	//  @0x9BFC70..@0x9BFCD0): FindNode_Impl (@0x88EB60) on
	//  this node, marker 0xB, params[0x30] = found node; a
	//  saved callstack bails immediately; when found:
	//  marker 1, entity-list op9 push of {params[0x30],
	//  params[0x08]} onto GlobalScriptsArray[65], marker 4,
	//  params[0x14]++. Then the scene's "ParticleDict"
	//  node's "Characters" child (GetScene @0x88C570 +
	//  FindNode_Impl) goes to params[0x18] (marker 5);
	//  *found = (Characters != 0) unless a saved callstack
	//  bails first.
	static void Helper_5EA800(ScriptThread* thread, int* outFound)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		node->_86B4B0(4);
		SetParamWord(node, 0x14, 0);
		static const char* const kEmitterNames[5] = {
			"Player Sound Emitter 1",
			"Player Sound Emitter 2",
			"Player Sound Emitter 3",
			"Player Sound Emitter 4",
			"Player Sound Emitter 5",
		};
		for (int i = 0; i < 5; ++i)
		{
			int args[2] = { 0, (int)(uintptr_t)kEmitterNames[i] };
			node->FindNode_Impl(args);
			const uint32_t foundWord = (uint32_t)args[0];
			node->_86B4B0(0xb);
			SetParamWord(node, 0x30, foundWord);
			if (thread->HasSavedCallStack())
				return;
			if (foundWord != 0)
			{
				node->_86B4B0(1);
				DataType* const listType = (DataType*)GlobalScriptsArray[65];
				if (listType)
				{
					uint32_t elemWord = foundWord;
					uint32_t listWord = ParamWord(node, 0x8);
					int* pp[2] = { (int*)&elemWord, (int*)&listWord };
					listType->PerformOperation(9, pp);
				}
				node->_86B4B0(4);
				SetParamWord(node, 0x14, ParamWord(node, 0x14) + 1);
			}
		}
		Node* const sceneNode = (Node*)node->GetScene();
		int dictArgs[2] = { 0, (int)(uintptr_t)"ParticleDict" };
		if (sceneNode)
			sceneNode->FindNode_Impl(dictArgs);
		Node* const dictNode = (Node*)(uintptr_t)(uint32_t)dictArgs[0];
		int charArgs[2] = { 0, (int)(uintptr_t)"Characters" };
		if (dictNode)
			dictNode->FindNode_Impl(charArgs);
		const uint32_t charsWord = (uint32_t)charArgs[0];
		node->_86B4B0(5);
		SetParamWord(node, 0x18, charsWord);
		if (thread->HasSavedCallStack())
			return;
		if (outFound)
			*outFound = (charsWord != 0) ? 1 : 0;
	}

	//  Purpose: indexed sound play helper @0x5EB570 (cdecl
	//  (thread, &index)): Cache marker 0xD6; marker 0xC on
	//  this node; params[0x34] = element *index of the Cache
	//  params[0x3D8] entity list; markers 1/0xB; params[0x30]
	//  = element params[0x24]-1 of this node's params[0x08]
	//  emitter list; _86A250(0x48, {params[0x34], -1})
	//  (@0x86A250) on the params[0x30] emitter. When no
	//  callstack was saved meanwhile: marker 8, params[0x24]
	//  advances by 1 (wrapping to 1 past params[0x14] in the
	//  two-step native sequence).
	static void Helper_5EB570(ScriptThread* thread, const int* indexPtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		node->_86B4B0(0xc);
		const int index = indexPtr ? *indexPtr : 0;
		SetParamWord(node, 0x34, ListElemWord(ParamWord(CacheScriptNode, 0x3d8), index));
		node->_86B4B0(1);
		node->_86B4B0(0xb);
		SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x8), (int)ParamWord(node, 0x24) - 1));
		int buf[2] = { (int)ParamWord(node, 0x34), -1 };
		Node* const emitter = ParamNode(node, 0x30);
		if (emitter)
			emitter->_86A250(0x48, buf);
		if (thread->HasSavedCallStack())
			return;
		node->_86B4B0(8);
		const int advanced = (int)ParamWord(node, 0x24) + 1;
		SetParamWord(node, 0x24, (uint32_t)advanced);
		if (advanced <= (int)ParamWord(node, 0x14))
			return;
		node->_86B4B0(8);
		if (ParamWord(node, 0x10) != 1)
			return;
		SetParamWord(node, 0x24, 1);
		node->_86B4B0(8);
		const int advanced2 = (int)ParamWord(node, 0x24) + 1;
		SetParamWord(node, 0x24, (uint32_t)advanced2);
		if (advanced2 <= (int)ParamWord(node, 0x14))
			return;
		node->_86B4B0(8);
		SetParamWord(node, 0x24, 1);
	}

	//  Purpose: indexed sound play with explicit volume/pitch
	//  helper @0x5EB420 (cdecl (thread, &args); args =
	//  {index, pitch, volume} floats): like Helper_5EB570
	//  (Cache marker 0xD6, marker 0xC, params[0x34] = Cache
	//  params[0x3D8] element args[0], markers 1/0xB,
	//  params[0x30] = element params[0x14]-1 of the
	//  params[0x08] list), then the emitter at params[0x30]
	//  gets SetVolume (@0x5EA6D0) from args volume (polled
	//  prop 0x1E2 on the params[0x34] node when args volume
	//  is negative, @0x86A6A0) and SetPitch (@0x5EA720) from
	//  args pitch (polled prop 0x1E6 likewise); props 0x1DC/
	//  0x1DD polled on params[0x34] go straight to the
	//  emitter's +0x6C/+0x70 floats (min/max range), and
	//  _86A250(0x49, {params[0x34], -1}) fires on it.
	static void Helper_5EB420(ScriptThread* thread, const int* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !args)
			return;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		node->_86B4B0(0xc);
		SetParamWord(node, 0x34, ListElemWord(ParamWord(CacheScriptNode, 0x3d8), args[0]));
		node->_86B4B0(1);
		node->_86B4B0(0xb);
		SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x8), (int)ParamWord(node, 0x14) - 1));
		Node* const slotNode = ParamNode(node, 0x34);
		Node* const emitter = ParamNode(node, 0x30);
		const float argPitch = *reinterpret_cast<const float*>(&args[1]);
		const float argVolume = *reinterpret_cast<const float*>(&args[2]);
		float volume = argVolume;
		if (volume < 0.0f)
			PollFloat_86A6A0(slotNode, 0x1e2, volume);
		EmitterSetVolume(emitter, volume);
		float pitch = argPitch;
		if (pitch < 0.0f)
			PollFloat_86A6A0(slotNode, 0x1e6, pitch);
		EmitterSetPitch(emitter, pitch);
		float rangeMin = 0.0f;
		PollFloat_86A6A0(slotNode, 0x1dc, rangeMin);
		if (emitter)
			*reinterpret_cast<float*>((char*)emitter + 0x6c) = rangeMin;
		float rangeMax = 0.0f;
		PollFloat_86A6A0(slotNode, 0x1dd, rangeMax);
		if (emitter)
			*reinterpret_cast<float*>((char*)emitter + 0x70) = rangeMax;
		int buf[2] = { (int)ParamWord(node, 0x34), -1 };
		if (emitter)
			emitter->_86A250(0x49, buf);
	}

	//  Purpose: emitter stop helper @0x5EB6C0 (cdecl
	//  (thread, 0)): marker 1 on this node; Cache marker
	//  0xD6; TriggerGlobalScript(0xE6, {Cache params[0x3D8]
	//  element 0, -1}) (@0x86A340) on element 0 of this
	//  node's params[0x08] emitter list.
	static void Helper_5EB6C0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		node->_86B4B0(1);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		int buf[2] = { (int)ListElemWord(ParamWord(CacheScriptNode, 0x3d8), 0), -1 };
		Node* const elem0 = ListElemNode(ParamWord(node, 0x8), 0);
		if (elem0)
			elem0->TriggerGlobalScript(0xe6, buf);
	}

	//  Purpose: emitter play helper @0x5EB730 (cdecl
	//  (thread, 0)): markers 1/0xB on this node; params[0x30]
	//  = element 0 of the params[0x08] list; Cache marker
	//  0xD6; marker 0xC here; params[0x34] = element 0 of the
	//  Cache params[0x3D8] list; _86A250(0x48,
	//  {params[0x34], -1}) (@0x86A250) on params[0x30].
	static void Helper_5EB730(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		node->_86B4B0(1);
		node->_86B4B0(0xb);
		SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x8), 0));
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		node->_86B4B0(0xc);
		SetParamWord(node, 0x34, ListElemWord(ParamWord(CacheScriptNode, 0x3d8), 0));
		int buf[2] = { (int)ParamWord(node, 0x34), -1 };
		Node* const emitter = ParamNode(node, 0x30);
		if (emitter)
			emitter->_86A250(0x48, buf);
	}

	//  Purpose: emitter list broadcast helper @0x5EB7C0
	//  (cdecl (thread, 0)): marker 1 on this node; for each
	//  element of the params[0x08] emitter list:
	//  TriggerGlobalScript(0x67, null) (@0x86A340) on the
	//  element; a saved callstack stops the loop; marker 1.
	static void Helper_5EB7C0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
			return;
		node->_86B4B0(1);
		const int count = ListCountWord(ParamWord(node, 0x8));
		for (int i = 0; i < count; ++i)
		{
			Node* const elem = ListElemNode(ParamWord(node, 0x8), i);
			if (elem)
				elem->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasSavedCallStack())
				return;
			node->_86B4B0(1);
		}
	}

	//  Handler native @0x5EA740 (field_60; thread handler for
	//  methods 0x13A/0x144): park thread with no frame
	//  adjust. State 0 parks (state 1, Sleeping set /
	//  SleepRealTime clear, scene-time read, deadline -1);
	//  states 1/2 gate on 2 (@0x48E8F0: -1 plain pop
	//  @0x48E470, 1 stays); any other state pops plainly.
	static void Handler_5EA740(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		if (state == 0)
		{
		}
		else if (state == 1 || state == 2)
		{
			if (thread->HasSavedCallStack())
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
		}
		else
		{
			thread->PopFromCallstack();
			return;
		}
		thread->SetCurrentStackState(1);
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Handler native @0x5EA7B0 (thread handler for method
	//  0x11E): state 0 sets state 1 and sleeps -1.0s
	//  (@0x48F2E0 SetSleepTime(-1.0f, false)); states 1/2
	//  gate on 2 (result 1 stays, anything else pops);
	//  every other path plain-pops (@0x48E470).
	static void Handler_5EA7B0(ScriptThread* thread)
	{
		const int state = thread->CurrentStackState();
		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if ((state == 1 || state == 2) && thread->HasSavedCallStack())
		{
			const int result = thread->PopFromStackAndSetCurrent(2);
			if (result == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Handler native @0x5EB860 (thread handler for methods
	//  0x93 and 0x590..0x5D7; 25 registered locals spanning
	//  slot 9 = genericres buffer, slots 17/19 = time words,
	//  slot 18 = desired sound mode from the params[0x2C]
	//  node's params[0x6C], slot 2 = current mode):
	//  jump table @0x5ED2A4, states 0..0x2A. State 0 adjusts
	//  0x1B stack words (@0x48E6A0), ReturnNews slot 9
	//  (@0x87AE70), copies parent params[0x68]/[0x48] into
	//  params[0x28]/[0x2C] (markers 9/0xA), sets slot 2 = -1,
	//  runs Helper_5EA800 (emitter discovery); when no
	//  "Characters" node was found it reinstalls itself via
	//  StoreMethodInformation(self, -1, null, node, null)
	//  (@0x48CDF0) and enters gate 1. Most states are
	//  saved-callstack gates (PopFromStackAndSetCurrent):
	//  -1 takes the pop tail (Delete slot 9 @0x87AE10,
	//  stack size -= 0x1B, pop @0x48E470), 1 returns, else
	//  falls through. The shared LAB_5EB951/LAB_5EBC88
	//  blocks refresh params[0x0C] (Cache params[0x3F0] list
	//  element params[0x04]), params[0x3C] = 1, slot 17 =
	//  Cache params[0x274] node's params[0x04] word and
	//  params[0x38] = params[0x08] element 0, set script
	//  priority 3 (@0x4A0C40) unless the parent's
	//  params[0x14] is 7, then dispatch on slot 18 (modes
	//  0x2A/8/0xB/0xA/0xF/0xE/0xD/0x11/0x19, else slot 2 =
	//  slot 18). Common tail LAB_5ECE36: breathing
	//  (parent params[0x14] == 7: prop 0x619-0x618 into
	//  slot 26, Helper_5EB570 index 0x34 retrigger past
	//  0x78 ticks) then state 0x27 + frame-wait tail, or
	//  state 0x29 + SetSleepTime(0.25f) (@0x48F2E0). The
	//  frame-wait tail (@0x5ECF30) writes
	//  [thread+0x30] = (SceneTimeSynced bit28 ?
	//  Scene::TotalFrames : Scene::NewFrameNumber) + 1.
	static void Handler_5EB860(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		auto popTail = [&]() {
			GenericResDelete(thread->CurrentLocalSlot(9));
			for (int i = 0; i < 0x1b; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		if (state < 0 || state > 0x2a)
		{
			popTail();
			return;
		}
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
		auto slot = [&](const int index) -> int& {
			return thread->CurrentLocalSlot(index);
		};
		auto emitter30Setup = [&]() {
			ScriptThread::CurrentScriptNode = node;
			if (node)
			{
				node->_86B4B0(1);
				node->_86B4B0(0xb);
			}
			SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x8), 0));
			Node* const emitter = ParamNode(node, 0x30);
			EmitterSetVolume(emitter, 1.0f);
			EmitterSetPitch(emitter, 1.0f);
			EmitterSetLooped(emitter, false);
		};
		auto cache274Time = [&]() -> uint32_t {
			return ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
		};

		if (state == 0)
		{
			thread->AdjustStackSize(0x1b);
			GenericResReturnNew(slot(9));
			Node* const parentNode = node ? node->m_Parent : nullptr;
			const uint32_t parent68 = ParamWord(parentNode, 0x68);
			if (node)
				node->_86B4B0(9);
			SetParamWord(node, 0x28, parent68);
			const uint32_t parent48 = ParamWord(parentNode, 0x48);
			if (node)
				node->_86B4B0(0xa);
			SetParamWord(node, 0x2c, parent48);
			slot(2) = -1;
			ScriptThread::CurrentScriptNode = node;
			int found = 0;
			Helper_5EA800(thread, &found);
			if (found == 0)
			{
				thread->StoreMethodInformation(&Handler_5EB860, -1, nullptr, node, nullptr);
				if (!gate(1))
					return;
			}
			goto Lab951;
		}
		if (state == 1)
		{
			if (!gate(1))
				return;
			goto Lab951;
		}
		if (state == 2)
		{
			if (!gate(2))
				return;
			goto LabBD79;
		}
		if (state == 3)
		{
			if (!gate(3))
				return;
			goto LabBE41;
		}
		if (state == 4)
		{
			if (!gate(4))
				return;
			goto LabEB5;
		}
		if (state == 5)
		{
			if (!gate(5))
				return;
			goto LabSleep6;
		}
		if (state == 6 || state == 7)
		{
			if (!gate(7))
				return;
			slot(18) = (int)ParamWord(ParamNode(node, 0x2c), 0x6c);
			goto LabCE2C;
		}
		if (state == 8)
		{
			if (!gate(8))
				return;
			goto LabCAC4;
		}
		if (state == 9 || state == 10)
		{
			if (!gate(10))
				return;
			goto LabCAC4;
		}
		if (state == 11)
		{
			if (!gate(11))
				return;
			goto LabTrigPosQuat11;
		}
		if (state == 12)
		{
			if (!gate(12))
				return;
			goto LabTrig5C2From12;
		}
		if (state == 13)
		{
			if (!gate(13))
				return;
			slot(2) = 8;
			goto LabTail;
		}
		if (state == 14)
		{
			if (!gate(14))
				return;
			goto LabTrig5C2From14;
		}
		if (state == 15)
		{
			if (!gate(15))
				return;
			goto LabTrigPosQuat14;
		}
		if (state == 16)
		{
			if (!gate(16))
				return;
			slot(2) = slot(18);
			goto LabTail;
		}
		if (state == 17)
		{
			if (!gate(17))
				return;
			slot(3) = 1;
			goto LabTail;
		}
		if (state == 18)
		{
			if (!gate(18))
				return;
			slot(2) = 0xf;
			goto LabTail;
		}
		if (state == 19)
		{
			if (!gate(19))
				return;
			slot(2) = 0xe;
			goto LabTail;
		}
		if (state == 20 || state == 21)
		{
			if (!gate(0x15))
				return;
			if (ParamWord(ParamNode(node, 0x28), 0x2b8) == 0)
			{
				ScriptThread::CurrentScriptNode = node;
				int callArgs[3];
				callArgs[0] = 9;
				const float pitch = -1.0f;
				const float volume = 0.8f;
				std::memcpy(&callArgs[1], &pitch, sizeof(float));
				std::memcpy(&callArgs[2], &volume, sizeof(float));
				Helper_5EB420(thread, callArgs);
				goto LabGate17;
			}
			{
				ScriptThread::CurrentScriptNode = node;
				int idx = 0x57;
				Helper_5EB570(thread, &idx);
			}
			if (!gate(0x16))
				return;
			goto LabSleep18;
		}
		if (state == 22)
		{
			if (!gate(0x16))
				return;
			goto LabSleep18;
		}
		if (state == 23)
			goto LabGate17;
		if (state == 24 || state == 25)
		{
			if (!gate(0x19))
				return;
			if (ParamWord(ParamNode(node, 0x28), 0x2b8) == 0)
			{
				ScriptThread::CurrentScriptNode = node;
				int callArgs[3];
				callArgs[0] = 0xb;
				const float pitch = -1.0f;
				const float volume = 0.7f;
				std::memcpy(&callArgs[1], &pitch, sizeof(float));
				std::memcpy(&callArgs[2], &volume, sizeof(float));
				Helper_5EB420(thread, callArgs);
				goto LabGate1B;
			}
			{
				ScriptThread::CurrentScriptNode = node;
				int idx = 0x58;
				Helper_5EB570(thread, &idx);
			}
			goto LabGate1A;
		}
		if (state == 26)
			goto LabGate1A;
		if (state == 27)
			goto LabGate1B;
		if (state == 28)
		{
			if (!gate(0x1c))
				return;
			{
				ScriptThread::CurrentScriptNode = node;
				int callArgs[3];
				callArgs[0] = 0xa;
				const float pitch = 1.9f;
				const float volume = 0.9f;
				std::memcpy(&callArgs[1], &pitch, sizeof(float));
				std::memcpy(&callArgs[2], &volume, sizeof(float));
				Helper_5EB420(thread, callArgs);
			}
			if (!gate(0x1d))
				return;
			goto LabC348;
		}
		if (state == 29)
		{
			if (!gate(0x1d))
				return;
			goto LabC348;
		}
		if (state == 30)
		{
			if (!gate(0x1e))
				return;
			slot(3) = 1;
			goto LabC459;
		}
		if (state == 31)
		{
			if (!gate(0x1f))
				return;
			goto Lab19Setup;
		}
		if (state == 32)
		{
			if (!gate(0x20))
				return;
			*reinterpret_cast<float*>(&slot(25)) = 0.0f;
			goto LabC0CB;
		}
		if (state == 33)
		{
			if (!gate(0x21))
				return;
			thread->SetCurrentStackState(0x22);
			goto LabFrameWait;
		}
		if (state == 34 || state == 35)
		{
			if (!gate(0x23))
				return;
			goto LabC0CB;
		}
		if (state == 36)
		{
			if (!gate(0x24))
				return;
			goto Lab119;
		}
		if (state == 37)
		{
			if (!gate(0x25))
				return;
			goto LabTail;
		}
		if (state == 38)
		{
			if (!gate(0x26))
				return;
			slot(17) = (int)cache274Time();
			goto Lab1A;
		}
		if (state == 39 || state == 40)
		{
			if (!gate(0x28))
				return;
			goto LabC88;
		}
		if (state == 41 || state == 42)
		{
			if (!gate(0x2a))
				return;
			goto LabC88;
		}
		popTail();
		return;

	Lab951:
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0xc, ListElemWord(ParamWord(CacheScriptNode, 0x3f0), (int)ParamWord(node, 0x4)));
		if (node)
			node->_86B4B0(0xe);
		SetParamWord(node, 0x3c, 1);
		slot(3) = 0;
		slot(17) = (int)cache274Time();
		if (node)
		{
			node->_86B4B0(1);
			node->_86B4B0(0xd);
		}
		SetParamWord(node, 0x38, ListElemWord(ParamWord(node, 0x8), 0));
		if (ParamWord(node ? node->m_Parent : nullptr, 0x14) != 7 && node)
			node->SetScriptPriority(3);
		goto LabC88;

	LabC88:
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		if (node)
			node->_86B4B0(2);
		SetParamWord(node, 0xc, ListElemWord(ParamWord(CacheScriptNode, 0x3f0), (int)ParamWord(node, 0x4)));
		slot(18) = (int)ParamWord(ParamNode(node, 0x2c), 0x6c);
		if (slot(18) == 0xa)
			goto LabBD79;
		if (slot(2) != 0xa)
			goto LabBD79;
		slot(3) = 0;
		{
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c);
			if (target)
				target->_86B4B0(0xd6);
			uint32_t buf[2] = { ListElemWord(ParamWord(CacheScriptNode, 0x3d8), 4), 0 };
			SendScript_869E60(target, -16, buf);
		}
		if (!gate(2))
			return;
		goto LabBD79;

	LabBD79:
		if (slot(18) == 0xd && slot(2) == 0xd)
			EmitterSetPitch(ParamNode(node, 0x38), 1.0f);
		if (slot(18) == 0x11 && slot(2) == 0x11)
		{
			slot(3) = 0;
			emitter30Setup();
		}
		goto LabBE41;

	LabBE41:
		if (!gate(3))
			return;
		EmitterSetPitch(ParamNode(node, 0x38), 1.0f);
		EmitterSetVolume(ParamNode(node, 0x38), 1.0f);
		if (Node* const emitter38 = ParamNode(node, 0x38))
			emitter38->_86A250(0x44, nullptr);
		if (!gate(4))
			return;
		goto LabEB5;

	LabEB5:
		{
			Node* const parentNode = node ? node->m_Parent : nullptr;
			Node* const target74 = ParamNode(parentNode, 0x74);
			if (target74)
			{
				target74->_86B4B0(3);
				SetParamWord(target74, 0x14, slot(18) == 0x11 ? 1 : 0);
			}
		}
		goto LabModeDispatch;

	LabModeDispatch:
		switch (slot(18))
		{
		case 0x2a:
			slot(19) = (int)cache274Time();
			goto LabCE2C;
		case 8:
			goto LabCA7F;
		case 0xb:
			goto LabC6B9;
		case 0xa:
			goto LabC56C;
		case 0xf:
			if (slot(2) == 0xf)
				goto LabTail;
			{
				ScriptThread::CurrentScriptNode = node;
				int idx = 0xb;
				Helper_5EB570(thread, &idx);
			}
			if (!gate(0x12))
				return;
			slot(2) = 0xf;
			goto LabTail;
		case 0xe:
			if (slot(2) == 0xe)
				goto LabTail;
			{
				ScriptThread::CurrentScriptNode = node;
				int idx = 0xc;
				Helper_5EB570(thread, &idx);
			}
			if (!gate(0x13))
				return;
			slot(2) = 0xe;
			goto LabTail;
		case 0xd:
			goto LabC49F;
		case 0x11:
			goto LabC24B;
		case 0x19:
			goto LabBF65;
		default:
			slot(2) = slot(18);
			goto LabTail;
		}

	LabBF65:
		if (slot(2) == 0x19)
			goto LabTail;
		slot(2) = 0x19;
		emitter30Setup();
		if (!gate(0x1f))
			return;
		goto Lab19Setup;

	Lab19Setup:
		EmitterSetLooped(ParamNode(node, 0x38), true);
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		slot(24) = (int)ListElemWord(ParamWord(CacheScriptNode, 0x3d8), 0xc4 / 4);
		{
			float vol = 0.0f;
			PollFloat_86A6A0((Node*)(uintptr_t)(uint32_t)slot(24), 0x1e2, vol);
			EmitterSetVolume(ParamNode(node, 0x38), vol);
			float pitch = 0.0f;
			PollFloat_86A6A0((Node*)(uintptr_t)(uint32_t)slot(24), 0x1e6, pitch);
			EmitterSetPitch(ParamNode(node, 0x38), pitch);
		}
		{
			int buf[2] = { slot(24), -1 };
			Node* const emitter38 = ParamNode(node, 0x38);
			if (emitter38)
				emitter38->_86A250(0x49, buf);
		}
		if (!gate(0x20))
			return;
		*reinterpret_cast<float*>(&slot(25)) = 0.0f;
		goto LabC0CB;

	LabC0CB:
		if (ParamWord(ParamNode(node, 0x2c), 0x6c) == 0x19)
		{
			float timer = *reinterpret_cast<const float*>(&slot(25)) + Scene::TimePassed;
			*reinterpret_cast<float*>(&slot(25)) = timer;
			if (timer > 0.2f)
			{
				*reinterpret_cast<float*>(&slot(25)) = 0.0f;
				float randF = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&randF);
				if (randF > 0.7f)
				{
					int randBuf[2] = { 0, 7 };
					if (tBuiltin)
						tBuiltin->Rand_integer(randBuf);
					slot(11) = randBuf[0];
					ScriptThread::CurrentScriptNode = node;
					int idx = slot(11) + 0x1e;
					Helper_5EB570(thread, &idx);
					if (!gate(0x21))
						return;
				}
			}
			thread->SetCurrentStackState(0x22);
			goto LabFrameWait;
		}
		if (Node* const emitter38 = ParamNode(node, 0x38))
			emitter38->_86A250(0x44, nullptr);
		if (!gate(0x24))
			return;
		goto Lab119;

	Lab119:
		emitter30Setup();
		if (!gate(0x25))
			return;
		goto LabTail;

	LabC49F:
		if (slot(2) == 0xd)
			goto LabBc00;
		thread->SetCurrentStackState(0x14);
		thread->SetSleepTime(0.2f, false);
		return;

	LabBc00:
		slot(2) = 0xd;
		goto LabTail;

	LabC24B:
		if (slot(2) == 0x11)
			goto LabC348;
		slot(2) = 0x11;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		slot(22) = (int)ListElemWord(ParamWord(CacheScriptNode, 0x3d8), 0x34 / 4);
		EmitterSetLooped(ParamNode(node, 0x38), true);
		{
			int buf[2] = { slot(22), -1 };
			Node* const emitter38 = ParamNode(node, 0x38);
			if (emitter38)
				emitter38->_86A250(0x49, buf);
		}
		if (!gate(0x1c))
			return;
		{
			ScriptThread::CurrentScriptNode = node;
			int callArgs[3];
			callArgs[0] = 0xa;
			const float pitch = 1.9f;
			const float volume = 0.9f;
			std::memcpy(&callArgs[1], &pitch, sizeof(float));
			std::memcpy(&callArgs[2], &volume, sizeof(float));
			Helper_5EB420(thread, callArgs);
		}
		if (!gate(0x1d))
			return;
		goto LabC348;

	LabC348:
		{
			Node* const node28 = ParamNode(node, 0x28);
			const float vx = ParamFloat(node28, 0x108);
			const float vy = ParamFloat(node28, 0x10c);
			const float vz = ParamFloat(node28, 0x110);
			float speed = (vx * vx + vy * vy + vz * vz) * 0.004f;
			if (speed > 1.0f)
				speed = 1.0f;
			*reinterpret_cast<float*>(&slot(23)) = speed;
			if (speed > 0.15f && slot(3) == 0)
			{
				ScriptThread::CurrentScriptNode = node;
				int idx = 0xc;
				Helper_5EB570(thread, &idx);
				if (!gate(0x1e))
					return;
				slot(3) = 1;
			}
		}
		goto LabC459;

	LabC459:
		{
			const float speed = *reinterpret_cast<const float*>(&slot(23));
			EmitterSetPitch(ParamNode(node, 0x38), speed * 0.5f + 0.3f);
			EmitterSetVolume(ParamNode(node, 0x38), speed + 0.7f);
		}
		slot(2) = 0x11;
		goto LabTail;

	LabC56C:
		{
			Node* const node28 = ParamNode(node, 0x28);
			const float vy = ParamFloat(node28, 0x10c);
			const float drop = 0.0f - vy;
			*reinterpret_cast<float*>(&slot(21)) = drop;
			slot(2) = 0xa;
			if (drop >= 18.0f && slot(3) == 0)
			{
				if ((node28 ? node28->m_Parent : nullptr) == (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84))
				{
					Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c);
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xd6);
					uint32_t buf[2] = { ListElemWord(ParamWord(CacheScriptNode, 0x3d8), 4), (uint32_t)(uintptr_t)node28 };
					SendScript_869E60(target, -15, buf);
					if (!gate(0x11))
						return;
				}
				slot(3) = 1;
			}
		}
		goto LabTail;

	LabC6B9:
		if (slot(2) == 0xb)
			goto LabTail;
		if (slot(2) == 0xa)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xd6);
			slot(20) = (int)ListElemWord(ParamWord(CacheScriptNode, 0x3d8), 2);
			emitter30Setup();
			{
				int buf[2] = { slot(20), -1 };
				Node* const emitter30 = ParamNode(node, 0x30);
				if (emitter30)
					emitter30->_86A250(0x49, buf);
			}
			if (!gate(0xe))
				return;
		}
		goto LabTrig5C2From14;

	LabTrig5C2From14:
		if (node)
			node->TriggerGlobalScript(0x5c2, nullptr);
		if (!gate(0xf))
			return;
		goto LabTrigPosQuat14;

	LabTrig5C2From12:
		if (node)
			node->TriggerGlobalScript(0x5c2, nullptr);
		if (!gate(0xd))
			return;
		slot(2) = 8;
		goto LabTail;

	LabTrigPosQuat11:
		TriggerPosQuat_F6(ParamNode(node, 0xc), ParamNode(node, 0x28), ParamNode(node, 0x28), node);
		if (!gate(0xc))
			return;
		if (node)
			node->TriggerGlobalScript(0x5c2, nullptr);
		if (!gate(0xd))
			return;
		slot(2) = 8;
		goto LabTail;

	LabTrigPosQuat14:
		TriggerPosQuat_F6(ParamNode(node, 0xc), ParamNode(node, 0x28), ParamNode(node, 0x28), node);
		if (!gate(0x10))
			return;
		slot(2) = slot(18);
		goto LabTail;

	LabCA7F:
		if (slot(2) == (int)ParamWord(ParamNode(node, 0x2c), 0x6c))
			goto LabTail;
		ScriptThread::CurrentScriptNode = node;
		Helper_5EB730(thread);
		if (!gate(8))
			return;
		goto LabCAC4;

	LabCAC4:
		if (ParamWord(ParamNode(node, 0x2c), 0x6c) == 8)
		{
			thread->SetCurrentStackState(9);
			goto LabFrameWait;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_5EB6C0(thread);
		if (!gate(0xb))
			return;
		goto LabTrigPosQuat11;

	LabCE2C:
		if (slot(18) == 0x2a)
		{
			TriggerPosQuat_F6(ParamNode(node, 0xc), ParamNode(node, 0x28), ParamNode(node, 0x28), node);
			if (!gate(5))
				return;
			goto LabSleep6;
		}
		goto LabTail;

	LabSleep6:
		{
			const uint32_t now = cache274Time();
			if ((int32_t)(now - (uint32_t)slot(19)) > 8)
				slot(19) = (int)(now + 0x96);
		}
		thread->SetCurrentStackState(6);
		thread->SetSleepTime(0.02f, false);
		return;

	LabGate17:
		if (!gate(0x17))
			return;
		goto LabSleep18;

	LabSleep18:
		thread->SetCurrentStackState(0x18);
		thread->SetSleepTime(0.2f, false);
		return;

	LabGate1A:
		if (!gate(0x1a))
			return;
		goto LabBc00;

	LabGate1B:
		if (!gate(0x1b))
			return;
		goto LabBc00;

	LabTail:
		{
			Node* const parentNode = node ? node->m_Parent : nullptr;
			if (ParamWord(parentNode, 0x14) == 7)
			{
				Node* const pollNode = ParamNode(parentNode, 0x58);
				float f619 = 0.0f;
				float f618 = 0.0f;
				PollFloat_86A6A0(pollNode, 0x619, f619);
				PollFloat_86A6A0(pollNode, 0x618, f618);
				const float diff = f619 - f618;
				*reinterpret_cast<float*>(&slot(26)) = diff;
				if (diff > 0.0f && diff < 300.0f &&
				    (int32_t)(cache274Time() - (uint32_t)slot(17)) > 0x78)
				{
					ScriptThread::CurrentScriptNode = node;
					int idx = 0x34;
					Helper_5EB570(thread, &idx);
					if (!gate(0x26))
						return;
					slot(17) = (int)cache274Time();
				}
			}
		}
		goto Lab1A;

	Lab1A:
		if (ParamWord(node ? node->m_Parent : nullptr, 0x14) == 7)
		{
			thread->SetCurrentStackState(0x27);
			goto LabFrameWait;
		}
		thread->SetCurrentStackState(0x29);
		thread->SetSleepTime(0.25f, false);
		return;

	LabFrameWait:
		thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		return;
	}

	//  Purpose: method 0x93 state @0x5EB160: slot 13 = 0;
	//  while slot13 <= (params[0x08] emitter count - 1):
	//  marker 1 on this node, SetNoUpdatePos(true)
	//  (@0x4B8FB0) on list element slot13, slot13++. Then
	//  SendScript(-65, {parent node word, 0}) (@0x869E60)
	//  to the Cache params[0x254] node's params[0x3C] node;
	//  Decrease tail.
	static void State_5EB160(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(13) = 0;
		while (thread->CurrentLocalSlot(13) <= ListCountWord(ParamWord(node, 0x8)) - 1)
		{
			if (node)
				node->_86B4B0(1);
			EmitterSetNoUpdatePos(ListElemNode(ParamWord(node, 0x8), thread->CurrentLocalSlot(13)), true);
			thread->CurrentLocalSlot(13) = thread->CurrentLocalSlot(13) + 1;
		}
		uint32_t buf[2] = { (uint32_t)(uintptr_t)(node ? node->m_Parent : nullptr), 0 };
		SendScript_869E60(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c), -65, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x11E state @0x5EEE20: install thread
	//  proc Handler_5EB860 for this node via
	//  StoreMethodInformation(Handler_5EA7B0, -1,
	//  Handler_5EB860, node, GlobalScriptsArray[201])
	//  (@0x48CDF0 wrapper; index (0xA3BAC8-0xA3B7A4)/4 =
	//  201), then Decrease.
	static void State_5EEE20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5EA7B0, -1, &Handler_5EB860, node, (Scriptbaked*)GlobalScriptsArray[201]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x13A state @0x5EAA90: install thread
	//  proc Handler_5EA7B0 via StoreMethodInformation
	//  (Handler_5EA740, 0, Handler_5EA7B0, node,
	//  GlobalScriptsArray[201]) (@0x48CE10 wrapper), then
	//  Decrease.
	static void State_5EAA90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_5EA740, 0, &Handler_5EA7B0, node, (Scriptbaked*)GlobalScriptsArray[201]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x144 state @0x5EB840: broadcast
	//  Helper_5EB7C0 (TriggerGlobalScript 0x67 to every
	//  emitter in the params[0x08] list), then Decrease.
	static void State_5EB840(ScriptThread* thread, void*)
	{
		Helper_5EB7C0(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x590 state @0x5ED400: play sound
	//  index 0x87 via Helper_5EB570, then Decrease.
	static void State_5ED400(ScriptThread* thread, void*)
	{
		int idx = 0x87;
		Helper_5EB570(thread, &idx);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5A3 state @0x5EDDA0: Rand_integer
	//  (bound 2) (@0x484F80 on tBuiltin) into slot 11; play
	//  index slot11+0x1C via Helper_5EB570; Decrease.
	static void State_5EDDA0(ScriptThread* thread, void*)
	{
		int randBuf[2] = { 0, 2 };
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		thread->CurrentLocalSlot(11) = randBuf[0];
		int idx = randBuf[0] + 0x1c;
		Helper_5EB570(thread, &idx);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5A4 state @0x5EDC80: Rand_number
	//  (@0x484FA0) must be under 0.6 ([0x9BE5B4]) or Decrease
	//  directly. The parent's params[0x24] node (or its
	//  params[0x58] node when that word is 0) is polled for
	//  prop 0x2AF (resp. 0x285) (@0x86A6A0) into slot 14;
	//  for tier values 4/0xB/0x16/0x1C/0x1D play
	//  Rand_integer(bound 2)+0x2A, else
	//  Rand_integer(bound 3)+0x27, via Helper_5EB570.
	static void State_5EDC80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		float randF = 0.0f;
		if (tBuiltin)
			tBuiltin->Rand_number(&randF);
		if (!(0.6f > randF))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const parentNode = node ? node->m_Parent : nullptr;
		uint32_t tier = 0;
		if (ParamWord(parentNode, 0x24) != 0)
			PollWord_86A6A0(ParamNode(parentNode, 0x24), 0x2af, tier);
		else
			PollWord_86A6A0(ParamNode(parentNode, 0x58), 0x285, tier);
		thread->CurrentLocalSlot(14) = (int)tier;
		int idx = 0;
		if (tier == 4 || tier == 0xb || tier == 0x16 || tier == 0x1c || tier == 0x1d)
		{
			int randBuf[2] = { 0, 2 };
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			thread->CurrentLocalSlot(11) = randBuf[0];
			idx = randBuf[0] + 0x2a;
		}
		else
		{
			int randBuf[2] = { 0, 3 };
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			thread->CurrentLocalSlot(11) = randBuf[0];
			idx = randBuf[0] + 0x27;
		}
		Helper_5EB570(thread, &idx);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5A5 state @0x5EB200: Rand_number
	//  (@0x484FA0) over 0.9 ([0x9B38F0]) requires the parent
	//  to be the Common params[0x84] node or Decrease fires
	//  at once. The parent tier (prop 0x2AF on parent
	//  params[0x24] / prop 0x285 on params[0x58], @0x86A6A0)
	//  goes to slot 14; tiers 4/0xB/0x16/0x1C/0x1D pick a
	//  random element of the Cache params[0x4C4] list
	//  (marker 0x111), others of the Cache params[0x4C0]
	//  list (marker 0x110); an empty list Decreases.
	//  SendScript(-15, {element, parent word}) (@0x869E60)
	//  to the Cache params[0x254] node's params[0x3C] node.
	static void State_5EB200(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		float randF = 0.0f;
		if (tBuiltin)
			tBuiltin->Rand_number(&randF);
		Node* const parentNode = node ? node->m_Parent : nullptr;
		if (!(0.9f > randF) && parentNode != (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t tier = 1;
		if (ParamWord(parentNode, 0x24) != 0)
			PollWord_86A6A0(ParamNode(parentNode, 0x24), 0x2af, tier);
		else
			PollWord_86A6A0(ParamNode(parentNode, 0x58), 0x285, tier);
		thread->CurrentLocalSlot(14) = (int)tier;
		const bool use4C4 = (tier == 4 || tier == 0xb || tier == 0x16 || tier == 0x1c || tier == 0x1d);
		const uint32_t listWord = ParamWord(CacheScriptNode, use4C4 ? 0x4c4 : 0x4c0);
		const int marker = use4C4 ? 0x111 : 0x110;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0((uint32_t)marker);
		const int count = ListCountWord(listWord);
		thread->CurrentLocalSlot(15) = count;
		if (count > 0)
		{
			int randBuf[2] = { 0, count };
			if (tBuiltin)
				tBuiltin->Rand_integer(randBuf);
			thread->CurrentLocalSlot(11) = randBuf[0];
			Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c);
			if (target)
				target->_86B4B0((uint32_t)marker);
			uint32_t buf[2] = { ListElemWord(listWord, randBuf[0]), (uint32_t)(uintptr_t)parentNode };
			SendScript_869E60(target, -15, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5A7 state @0x5EDE10: Rand_integer
	//  (bound 3) into slot 11; play index slot11+0x54 via
	//  Helper_5EB570; Decrease.
	static void State_5EDE10(ScriptThread* thread, void*)
	{
		int randBuf[2] = { 0, 3 };
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		thread->CurrentLocalSlot(11) = randBuf[0];
		int idx = randBuf[0] + 0x54;
		Helper_5EB570(thread, &idx);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5B3 state @0x5ED9E0: params[0x10]
	//  modes 2..5 first marker 1 and TriggerGlobalScript
	//  (0x67, null) (@0x86A340) on emitter-list element
	//  mode-1 (a saved callstack Decreases after the
	//  trigger). Then marker 3, params[0x10] = 0, play
	//  index 0x26; saved bail; slot 11 = Rand_integer
	//  (bound 3), 1 remapped to 0, play slot11+0x54; saved
	//  bail; when the parent is the Common params[0x84]
	//  node and Rand_number (@0x484FA0) is under 0.3
	//  ([0x9B74EC]) play index 2.
	static void State_5ED9E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const int mode = (int)ParamWord(node, 0x10);
		if (mode >= 2 && mode <= 5)
		{
			if (node)
				node->_86B4B0(1);
			Node* const elem = ListElemNode(ParamWord(node, 0x8), mode - 1);
			if (elem)
				elem->TriggerGlobalScript(0x67, nullptr);
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		if (node)
			node->_86B4B0(3);
		SetParamWord(node, 0x10, 0);
		{
			int idx = 0x26;
			Helper_5EB570(thread, &idx);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		int randBuf[2] = { 0, 3 };
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		thread->CurrentLocalSlot(11) = randBuf[0];
		if (randBuf[0] == 1)
			thread->CurrentLocalSlot(11) = 0;
		{
			int idx = thread->CurrentLocalSlot(11) + 0x54;
			Helper_5EB570(thread, &idx);
		}
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		float randF = 0.0f;
		if (tBuiltin)
			tBuiltin->Rand_number(&randF);
		if ((node ? node->m_Parent : nullptr) == (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84) &&
		    0.3f > randF)
		{
			int idx = 2;
			Helper_5EB570(thread, &idx);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5B9 state @0x5ED8B0: slot 11 =
	//  Rand_integer(bound 2); Cache marker 0xD6; marker 0xC;
	//  params[0x34] = Cache params[0x3D8] element 28;
	//  emitter element 0 gets volume/pitch 1 and looped off;
	//  when unsaved, _86A250(0x48, {params[0x34], -1}) on it
	//  and slot 2 = -1.
	static void State_5ED8B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int randBuf[2] = { 0, 2 };
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		thread->CurrentLocalSlot(11) = randBuf[0];
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x34, ListElemWord(ParamWord(CacheScriptNode, 0x3d8), 0x70 / 4));
		if (node)
		{
			node->_86B4B0(1);
			node->_86B4B0(0xb);
		}
		SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x8), 0));
		Node* const emitter = ParamNode(node, 0x30);
		EmitterSetVolume(emitter, 1.0f);
		EmitterSetPitch(emitter, 1.0f);
		EmitterSetLooped(emitter, false);
		if (!thread->HasSavedCallStack())
		{
			if (node)
			{
				node->_86B4B0(1);
				node->_86B4B0(0xb);
			}
			SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x8), 0));
			int buf[2] = { (int)ParamWord(node, 0x34), -1 };
			Node* const emitter2 = ParamNode(node, 0x30);
			if (emitter2)
				emitter2->_86A250(0x48, buf);
			if (!thread->HasSavedCallStack())
				thread->CurrentLocalSlot(2) = -1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5BB state @0x5EDBC0: play index 1
	//  via Helper_5EB570; saved bail; Cache marker 0xD6;
	//  marker 0xC; params[0x34] = Cache params[0x3D8]
	//  element 37; markers 1/0xB; params[0x30] = emitter
	//  element 0; _86A250(0x48, {params[0x34], -1}) on it.
	static void State_5EDBC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int idx = 1;
		Helper_5EB570(thread, &idx);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x34, ListElemWord(ParamWord(CacheScriptNode, 0x3d8), 0x94 / 4));
		if (node)
		{
			node->_86B4B0(1);
			node->_86B4B0(0xb);
		}
		SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x8), 0));
		int buf[2] = { (int)ParamWord(node, 0x34), -1 };
		Node* const emitter = ParamNode(node, 0x30);
		if (emitter)
			emitter->_86A250(0x48, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5C2 state @0x5EDF40 (per-frame sound
	//  mode dispatch): when the params[0x28] node's
	//  params[0x2B8] is set, play index 0x57/0x58 (by
	//  params[0x3C]) and fall to the marker/toggle tail.
	//  Otherwise slot 16 = 1 (cleared when the Cache
	//  params[0x274] time word is within 0x14 of
	//  params[0x20] -- which then refreshes to it with
	//  marker 7 -- or when the parent's LOD distance
	//  (@0x493F70) exceeds 12.0 ([0x9BE21C]) and its
	//  params[0x14] is not 7). Mode is the params[0x28]
	//  node's params[0x68]: 2/0xA trigger the positional
	//  block then index 7/8 by params[0x3C]; 1/8 play
	//  9/0xA; 4 triggers twice then 5/6; 7/9 play 0x85;
	//  3 triggers then 0x83/0x84; 0xB plays 0x57/0x58;
	//  default plays 7/8 (all gated on params[0x28]
	//  params[0x40] / slot 16). Tail marker 0xE toggles
	//  params[0x3C] to (old == 0).
	static void State_5EDF40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node28 = ParamNode(node, 0x28);
		Node* const node2c = ParamNode(node, 0x2c);
		Node* const parentNode = node ? node->m_Parent : nullptr;
		if (ParamWord(node28, 0x2b8) != 0)
		{
			int idx = ParamWord(node, 0x3c) != 0 ? 0x57 : 0x58;
			Helper_5EB570(thread, &idx);
			goto TailMarker;
		}
		thread->CurrentLocalSlot(16) = 1;
		{
			const uint32_t now = ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
			if ((int32_t)(now - ParamWord(node, 0x20)) >= 0x14)
			{
				if (node)
					node->_86B4B0(7);
				SetParamWord(node, 0x20, now);
			}
			else
				thread->CurrentLocalSlot(16) = 0;
		}
		if (ParamWord(parentNode, 0x14) != 7)
		{
			const float lodDist = parentNode ? parentNode->GetLodDistance() : 0.0f;
			if (lodDist > 12.0f)
				thread->CurrentLocalSlot(16) = 0;
		}
		if (ParamWord(node2c, 0x6c) == 0x22)
			goto TailMarker;
		{
			const int mode = (int)ParamWord(node28, 0x68);
			if (mode == 2 || mode == 0xa)
			{
				TriggerPosQuat_F6(ParamNode(node, 0xc), node28, parentNode, node);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (thread->CurrentLocalSlot(16) == 0)
					goto TailMarker;
				int idx = ParamWord(node, 0x3c) != 0 ? 7 : 8;
				Helper_5EB570(thread, &idx);
				goto TailMarker;
			}
			if (mode == 1 || mode == 8)
			{
				if (ParamWord(node28, 0x40) == 0)
					goto TailMarker;
				int idx = ParamWord(node, 0x3c) != 0 ? 9 : 0xa;
				Helper_5EB570(thread, &idx);
				goto TailMarker;
			}
			if (mode == 4)
			{
				TriggerPosQuat_F6(ParamNode(node, 0xc), node28, parentNode, node);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				TriggerPosQuat_F6(ParamNode(node, 0xc), node28, parentNode, node);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (thread->CurrentLocalSlot(16) == 0)
					goto TailMarker;
				int idx = ParamWord(node, 0x3c) != 0 ? 5 : 6;
				Helper_5EB570(thread, &idx);
				goto TailMarker;
			}
			if (mode == 7 || mode == 9)
			{
				if (ParamWord(node28, 0x40) == 0)
					goto TailMarker;
				int idx = 0x85;
				Helper_5EB570(thread, &idx);
				goto TailMarker;
			}
			if (mode == 3)
			{
				TriggerPosQuat_F6(ParamNode(node, 0xc), node28, parentNode, node);
				if (thread->HasSavedCallStack())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (thread->CurrentLocalSlot(16) == 0)
					goto TailMarker;
				int idx = ParamWord(node, 0x3c) != 0 ? 0x83 : 0x84;
				Helper_5EB570(thread, &idx);
				goto TailMarker;
			}
			if (mode == 0xb)
			{
				if (ParamWord(node28, 0x40) == 0)
					goto TailMarker;
				int idx = ParamWord(node, 0x3c) != 0 ? 0x57 : 0x58;
				Helper_5EB570(thread, &idx);
				goto TailMarker;
			}
			if (ParamWord(node28, 0x40) == 0)
				goto TailMarker;
			int idx = ParamWord(node, 0x3c) != 0 ? 7 : 8;
			Helper_5EB570(thread, &idx);
		}
	TailMarker:
		if (!thread->HasSavedCallStack())
		{
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x3c, ParamWord(node, 0x3c) == 0 ? 1 : 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5C3 state @0x5ED350: slot 3 = 0;
	//  markers 1/0xB; emitter element 0 gets volume/pitch 1
	//  and looped off; when unsaved, the params[0x38]
	//  emitter gets pitch/volume 1 and _86A250(0x44, null)
	//  (@0x86A250).
	static void State_5ED350(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(3) = 0;
		if (node)
		{
			node->_86B4B0(1);
			node->_86B4B0(0xb);
		}
		SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x8), 0));
		Node* const emitter30 = ParamNode(node, 0x30);
		EmitterSetVolume(emitter30, 1.0f);
		EmitterSetPitch(emitter30, 1.0f);
		EmitterSetLooped(emitter30, false);
		if (!thread->HasSavedCallStack())
		{
			Node* const emitter38 = ParamNode(node, 0x38);
			EmitterSetPitch(emitter38, 1.0f);
			EmitterSetVolume(emitter38, 1.0f);
			if (emitter38)
				emitter38->_86A250(0x44, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5C4 state @0x5EAAC0 (and the
	//  0x5C5 twin @0x5EAB90 with script 0xDB): slot 0 = 0;
	//  marker 1; while slot0 <= (params[0x08] count - 1):
	//  marker 1, TriggerGlobalScript(0x7E, null)
	//  (@0x86A340) on element slot0; a saved callstack
	//  breaks; slot0++ (count recomputed per iteration).
	static void State_5EAAC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(0) = 0;
		if (node)
			node->_86B4B0(1);
		while (thread->CurrentLocalSlot(0) <= ListCountWord(ParamWord(node, 0x8)) - 1)
		{
			if (node)
				node->_86B4B0(1);
			Node* const elem = ListElemNode(ParamWord(node, 0x8), thread->CurrentLocalSlot(0));
			if (elem)
				elem->TriggerGlobalScript(0x7e, nullptr);
			if (thread->HasSavedCallStack())
				break;
			thread->CurrentLocalSlot(0) = thread->CurrentLocalSlot(0) + 1;
		}
		thread->DecreaseStateMessageCount();
	}
	static void State_5EAB90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(0) = 0;
		if (node)
			node->_86B4B0(1);
		while (thread->CurrentLocalSlot(0) <= ListCountWord(ParamWord(node, 0x8)) - 1)
		{
			if (node)
				node->_86B4B0(1);
			Node* const elem = ListElemNode(ParamWord(node, 0x8), thread->CurrentLocalSlot(0));
			if (elem)
				elem->TriggerGlobalScript(0xdb, nullptr);
			if (thread->HasSavedCallStack())
				break;
			thread->CurrentLocalSlot(0) = thread->CurrentLocalSlot(0) + 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5C6 state @0x5ED430: Cache marker
	//  0xDC; TriggerGlobalScript(0xF6, {parent world pos,
	//  quat(0.7071, 0, 0, 0.7071)}) (@0x86A340) on element
	//  97 of the Cache params[0x3F0] list; when unsaved,
	//  play index 0x59 via Helper_5EB570.
	static void State_5ED430(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		float pos[3] = { 0.0f, 0.0f, 0.0f };
		if (Node* const parentNode = node ? node->m_Parent : nullptr)
		{
			Vector4f wp;
			wp.x = 0.0f;
			wp.y = 0.0f;
			wp.z = 0.0f;
			wp.a = 0.0f;
			parentNode->GetWorldPos(wp);
			pos[0] = wp.x;
			pos[1] = wp.y;
			pos[2] = wp.z;
		}
		const float kSqrtHalf = 0.7071070075035095f;
		float buf[7] = { pos[0], pos[1], pos[2], kSqrtHalf, 0.0f, 0.0f, kSqrtHalf };
		Node* const elem = ListElemNode(ParamWord(CacheScriptNode, 0x3f0), 0x184 / 4);
		if (elem)
			elem->TriggerGlobalScript(0xf6, buf);
		if (!thread->HasSavedCallStack())
		{
			int idx = 0x59;
			Helper_5EB570(thread, &idx);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5C7 state @0x5ED500 (args-driven):
	//  SendScript(-3, {params[0x28] params[0x2A4..0x2AC]})
	//  (@0x869E60) to the Cache params[0x298] node; the
	//  returned first float goes to slot 5. When nonzero
	//  and unsaved: ConvertFromWorldSpace (@0x88C960) on the
	//  params[0x28] node into slots 6-8, slot 7 = 0.02
	//  ([0x9B3BCC]), Cache marker 0xDC, TriggerGlobalScript
	//  (0xF8, {slot5, slots6-8, quat(0.7071,0,0,0.7071)})
	//  (@0x86A340) on Cache params[0x3F0] element 97, play
	//  index 0x59. Part B (also entered when *args == 0):
	//  past 0xF ticks since params[0x1C] (marker 6,
	//  refresh), the same send/convert with slot 7 = 0.1
	//  ([0x9B38F4]) and element 96.
	static void State_5ED500(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		const uint32_t* const argWords = args ? (const uint32_t*)args : nullptr;
		Node* const node28 = ParamNode(node, 0x28);
		Node* const cache298 = ParamNode(CacheScriptNode, 0x298);
		auto sendVec = [&]() {
			float vec[3] = { ParamFloat(node28, 0x2a4), ParamFloat(node28, 0x2a8), ParamFloat(node28, 0x2ac) };
			SendScript_869E60(cache298, -3, vec);
			*reinterpret_cast<float*>(&thread->CurrentLocalSlot(5)) = vec[0];
		};
		auto convertAndTrigger = [&](const float slot7Value, const int elemIndex) {
			float inVec[3] = { ParamFloat(node28, 0x2a4), ParamFloat(node28, 0x2a8), ParamFloat(node28, 0x2ac) };
			Vector4f in4;
			in4.x = inVec[0];
			in4.y = inVec[1];
			in4.z = inVec[2];
			in4.a = 0.0f;
			Vector4f out4;
			out4.x = 0.0f;
			out4.y = 0.0f;
			out4.z = 0.0f;
			out4.a = 0.0f;
			if (node28)
				node28->ConvertFromWorldSpace(out4, in4);
			*reinterpret_cast<float*>(&thread->CurrentLocalSlot(6)) = out4.x;
			*reinterpret_cast<float*>(&thread->CurrentLocalSlot(7)) = out4.y;
			*reinterpret_cast<float*>(&thread->CurrentLocalSlot(8)) = out4.z;
			*reinterpret_cast<float*>(&thread->CurrentLocalSlot(7)) = slot7Value;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xdc);
			const float kSqrtHalf = 0.7071070075035095f;
			float buf[8] = {
				*reinterpret_cast<const float*>(&thread->CurrentLocalSlot(5)),
				*reinterpret_cast<const float*>(&thread->CurrentLocalSlot(6)),
				*reinterpret_cast<const float*>(&thread->CurrentLocalSlot(7)),
				*reinterpret_cast<const float*>(&thread->CurrentLocalSlot(8)),
				kSqrtHalf, 0.0f, 0.0f, kSqrtHalf,
			};
			Node* const elem = ListElemNode(ParamWord(CacheScriptNode, 0x3f0), elemIndex);
			if (elem)
				elem->TriggerGlobalScript(0xf8, buf);
		};
		if (!argWords || argWords[0] != 0)
		{
			sendVec();
			if (!thread->HasSavedCallStack() &&
			    *reinterpret_cast<const float*>(&thread->CurrentLocalSlot(5)) != 0.0f)
			{
				convertAndTrigger(0.02f, 0x184 / 4);
				if (!thread->HasSavedCallStack())
				{
					int idx = 0x59;
					Helper_5EB570(thread, &idx);
					if (thread->HasSavedCallStack())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}
			if (thread->HasSavedCallStack())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		const uint32_t now = ParamWord(ParamNode(CacheScriptNode, 0x274), 0x4);
		if ((int32_t)(now - ParamWord(node, 0x1c)) <= 0xf)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (node)
			node->_86B4B0(6);
		SetParamWord(node, 0x1c, now);
		sendVec();
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		if (*reinterpret_cast<const float*>(&thread->CurrentLocalSlot(5)) == 0.0f)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		convertAndTrigger(0.1f, 96);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5C8 state @0x5EAC60: Cache marker
	//  0xDC; element 98 of the Cache params[0x3F0] list gets
	//  TriggerGlobalScript(0xF7, {parent params[0x50] word})
	//  (@0x86A340).
	static void State_5EAC60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xdc);
		uint32_t buf[1] = { ParamWord(node ? node->m_Parent : nullptr, 0x50) };
		Node* const elem = ListElemNode(ParamWord(CacheScriptNode, 0x3f0), 0x188 / 4);
		if (elem)
			elem->TriggerGlobalScript(0xf7, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5C9 state @0x5EACD0: slot 10 = -1;
	//  Delete+ReturnNew slot 9 (@0x87AE10/@0x87AE70). Loop:
	//  marker 4 on the Cache254 params[0x40] node, slot10++,
	//  then over the stride list at that node's params[0x14]
	//  (GlobalScriptsArray[403] base chain, [336] count/elems
	//  -- character_animation_ctrl State_50D8F0 precedent):
	//  while slot10 < count: Delete slot 9, Clone the
	//  element into slot 9 (@0x87AD80); when its first word
	//  is nonzero, poll prop 0xF5 (@0x86A6A0) on it and
	//  TriggerGlobalScript(0x586, null) (@0x86A340) on the
	//  Cache254 params[0x40] node (saved bail Decreases).
	//  Past the list: when the parent is the Common
	//  params[0x84] node and Rand_number (@0x484FA0) is at
	//  most 0.15 ([0x9BE2A4]), SendScript(-64, {target})
	//  (@0x869E60) to the Cache254 params[0x3C] node.
	static void State_5EACD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(10) = -1;
		GenericResDelete(thread->CurrentLocalSlot(9));
		GenericResReturnNew(thread->CurrentLocalSlot(9));
		DataType* const type403 = (DataType*)GlobalScriptsArray[403];
		DataType* const type336 = (DataType*)GlobalScriptsArray[336];
		const int32_t scale403 = type403 ? *(const int32_t*)((const char*)type403 + 0x24) : 0;
		const int32_t scale336 = type336 ? *(const int32_t*)((const char*)type336 + 0x24) : 0;
		for (;;)
		{
			Node* const listNode = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40);
			if (listNode)
				listNode->_86B4B0(4);
			thread->CurrentLocalSlot(10) = thread->CurrentLocalSlot(10) + 1;
			const uint32_t listWord = ParamWord(listNode, 0x14);
			int elemCount = 0;
			uint32_t elemBase = 0;
			if (listWord && scale336 != 0)
			{
				const uint32_t midWord = *(const uint32_t*)(uintptr_t)(listWord + 4);
				const uint32_t strideWord = midWord ? *(const uint32_t*)(uintptr_t)(midWord + 4 + (uint32_t)scale403 * 4) : 0;
				if (strideWord)
				{
					elemCount = (int)(*(const uint32_t*)(uintptr_t)(strideWord + 8)) / scale336;
					elemBase = *(const uint32_t*)(uintptr_t)(strideWord + 4);
				}
			}
			if (!(thread->CurrentLocalSlot(10) < elemCount))
				break;
			GenericResDelete(thread->CurrentLocalSlot(9));
			{
				const uint32_t* const srcWords = elemBase
					? (const uint32_t*)(uintptr_t)(elemBase + (uint32_t)(scale336 * thread->CurrentLocalSlot(10)) * 4)
					: nullptr;
				GenericResCloneInto(thread->CurrentLocalSlot(9), srcWords);
			}
			{
				uint32_t* const slotWords = (uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(9);
				if (slotWords && slotWords[0] != 0)
				{
					uint32_t polled = 0;
					PollWord_86A6A0((Node*)(uintptr_t)slotWords[0], 0xf5, polled);
					(void)polled;
					if (listNode)
						listNode->TriggerGlobalScript(0x586, nullptr);
					if (thread->HasSavedCallStack())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}
		}
		if ((node ? node->m_Parent : nullptr) != (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		float randF = 0.0f;
		if (tBuiltin)
			tBuiltin->Rand_number(&randF);
		if (0.15f < randF)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x254), 0x3c);
		uint32_t buf[1] = { (uint32_t)(uintptr_t)target };
		SendScript_869E60(target, -64, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5CA state @0x5ED850: play sound
	//  index 0x25 via Helper_5EB570, then Decrease.
	static void State_5ED850(ScriptThread* thread, void*)
	{
		int idx = 0x25;
		Helper_5EB570(thread, &idx);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5CB state @0x5ED880: play sound
	//  index 0xC via Helper_5EB570, then Decrease.
	static void State_5ED880(ScriptThread* thread, void*)
	{
		int idx = 0xc;
		Helper_5EB570(thread, &idx);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5CC state @0x5EAEC0 (0x5CD twin
	//  @0x5EAFA0 adds 0x16 instead of 0xE): Rand_integer
	//  (bound 8) into a temp stored at slot 11; Cache
	//  marker 0xD6; marker 0xC; params[0x34] = Cache
	//  params[0x3D8] element slot11+offset; markers 1/0xB;
	//  params[0x30] = emitter element 0;
	//  _86A250(0x48, {params[0x34], -1}) on it.
	static void State_5EAEC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int randBuf[2] = { 0, 8 };
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		thread->CurrentLocalSlot(11) = randBuf[0];
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x34, ListElemWord(ParamWord(CacheScriptNode, 0x3d8), thread->CurrentLocalSlot(11) + 0xe));
		if (node)
		{
			node->_86B4B0(1);
			node->_86B4B0(0xb);
		}
		SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x8), 0));
		int buf[2] = { (int)ParamWord(node, 0x34), -1 };
		Node* const emitter = ParamNode(node, 0x30);
		if (emitter)
			emitter->_86A250(0x48, buf);
		thread->DecreaseStateMessageCount();
	}
	static void State_5EAFA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int randBuf[2] = { 0, 8 };
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		thread->CurrentLocalSlot(11) = randBuf[0];
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xd6);
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x34, ListElemWord(ParamWord(CacheScriptNode, 0x3d8), thread->CurrentLocalSlot(11) + 0x16));
		if (node)
		{
			node->_86B4B0(1);
			node->_86B4B0(0xb);
		}
		SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x8), 0));
		int buf[2] = { (int)ParamWord(node, 0x34), -1 };
		Node* const emitter = ParamNode(node, 0x30);
		if (emitter)
			emitter->_86A250(0x48, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5CE state @0x5EB080: Cache marker
	//  0xE1; marker 0xC; params[0x34] = Cache params[0x404]
	//  element 3; markers 1/0xB; params[0x30] = emitter
	//  element 0; _86A250(0x48, {params[0x34], -1}) on it.
	static void State_5EB080(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xe1);
		if (node)
			node->_86B4B0(0xc);
		SetParamWord(node, 0x34, ListElemWord(ParamWord(CacheScriptNode, 0x404), 3));
		if (node)
		{
			node->_86B4B0(1);
			node->_86B4B0(0xb);
		}
		SetParamWord(node, 0x30, ListElemWord(ParamWord(node, 0x8), 0));
		int buf[2] = { (int)ParamWord(node, 0x34), -1 };
		Node* const emitter = ParamNode(node, 0x30);
		if (emitter)
			emitter->_86A250(0x48, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5CF state @0x5EB120: slot 2 = -1,
	//  then Decrease.
	static void State_5EB120(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(2) = -1;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5D0 state @0x5EB140: slot 12 = 2,
	//  then Decrease.
	static void State_5EB140(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(12) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5D1 state @0x5EDE80: play sound
	//  index 2 via Helper_5EB570, then Decrease.
	static void State_5EDE80(ScriptThread* thread, void*)
	{
		int idx = 2;
		Helper_5EB570(thread, &idx);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5D2 state @0x5EDEB0: play index 1
	//  via Helper_5EB570; saved bail; slot 11 =
	//  Rand_integer(bound 4); play slot11+0x1E.
	static void State_5EDEB0(ScriptThread* thread, void*)
	{
		int idx = 1;
		Helper_5EB570(thread, &idx);
		if (thread->HasSavedCallStack())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		int randBuf[2] = { 0, 4 };
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		thread->CurrentLocalSlot(11) = randBuf[0];
		int idx2 = randBuf[0] + 0x1e;
		Helper_5EB570(thread, &idx2);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5D3 state @0x5EEC60: play index 9
	//  (params[0x3C] set) or 0xA via Helper_5EB570; when
	//  unsaved, marker 0xE and params[0x3C] = (old == 0).
	static void State_5EEC60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int idx = ParamWord(node, 0x3c) != 0 ? 9 : 0xa;
		Helper_5EB570(thread, &idx);
		if (!thread->HasSavedCallStack())
		{
			if (node)
				node->_86B4B0(0xe);
			SetParamWord(node, 0x3c, ParamWord(node, 0x3c) == 0 ? 1 : 0);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5D4 state @0x5EECD0 (0x5D5 twin
	//  @0x5EED40 identical): Rand_integer(bound 3) into
	//  slot 11; play slot11+0x54 via Helper_5EB570.
	static void State_5EECD0(ScriptThread* thread, void*)
	{
		int randBuf[2] = { 0, 3 };
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		thread->CurrentLocalSlot(11) = randBuf[0];
		int idx = randBuf[0] + 0x54;
		Helper_5EB570(thread, &idx);
		thread->DecreaseStateMessageCount();
	}
	static void State_5EED40(ScriptThread* thread, void*)
	{
		int randBuf[2] = { 0, 3 };
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		thread->CurrentLocalSlot(11) = randBuf[0];
		int idx = randBuf[0] + 0x54;
		Helper_5EB570(thread, &idx);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5D6 state @0x5EB400: slot 12 = 2,
	//  then Decrease (twin of State_5EB140).
	static void State_5EB400(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(12) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: method 0x5D7 state @0x5EEDB0: Rand_integer
	//  (bound 3) into slot 11; play slot11+0x22 via
	//  Helper_5EB570.
	static void State_5EEDB0(ScriptThread* thread, void*)
	{
		int randBuf[2] = { 0, 3 };
		if (tBuiltin)
			tBuiltin->Rand_integer(randBuf);
		thread->CurrentLocalSlot(11) = randBuf[0];
		int idx = randBuf[0] + 0x22;
		Helper_5EB570(thread, &idx);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_sound_ctrl", "Node", false, true);
		
		inst->AddMember(0x156e, (char*)"0", 0);
		inst->AddMember(0x156f, nullptr, 0);
		inst->AddMember(0x1570, nullptr, 0);
		inst->AddMember(0x1571, (char*)"0", 0);
		inst->AddMember(0x1572, (char*)"5", 0);
		inst->AddMember(0x1573, nullptr, 0);
		inst->AddMember(0x1574, nullptr, 0);
		inst->AddMember(0x1575, nullptr, 0);
		inst->AddMember(0x1576, (char*)"2", 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x1577, nullptr, 0);
		inst->AddMember(0x1578, nullptr, 0);
		inst->AddMember(0x1579, nullptr, 0);
		inst->AddMember(0x157a, nullptr, 0);
		
		//  Native ctor 0x5eee50: field_60 0x5ea740, 34 methods, 27 locals (claim verified).
		inst->SetField60(&Handler_5EA740);
		inst->AddMethod(0x93, &Handler_5EB860, &State_5EB160);
		inst->AddMethod(0x11e, &Handler_5EA7B0, &State_5EEE20);
		inst->AddMethod(0x13a, &Handler_5EA740, &State_5EAA90);
		inst->AddMethod(0x144, &Handler_5EA740, &State_5EB840);
		inst->AddMethod(0x590, &Handler_5EB860, &State_5ED400);
		inst->AddMethod(0x5a3, &Handler_5EB860, &State_5EDDA0);
		inst->AddMethod(0x5a4, &Handler_5EB860, &State_5EDC80);
		inst->AddMethod(0x5a5, &Handler_5EB860, &State_5EB200);
		inst->AddMethod(0x5a7, &Handler_5EB860, &State_5EDE10);
		inst->AddMethod(0x5b3, &Handler_5EB860, &State_5ED9E0);
		inst->AddMethod(0x5b9, &Handler_5EB860, &State_5ED8B0);
		inst->AddMethod(0x5bb, &Handler_5EB860, &State_5EDBC0);
		inst->AddMethod(0x5c2, &Handler_5EB860, &State_5EDF40);
		inst->AddMethod(0x5c3, &Handler_5EB860, &State_5ED350);
		inst->AddMethod(0x5c4, &Handler_5EB860, &State_5EAAC0);
		inst->AddMethod(0x5c5, &Handler_5EB860, &State_5EAB90);
		inst->AddMethod(0x5c6, &Handler_5EB860, &State_5ED430);
		inst->AddMethod(0x5c7, &Handler_5EB860, &State_5ED500);
		inst->AddMethod(0x5c8, &Handler_5EB860, &State_5EAC60);
		inst->AddMethod(0x5c9, &Handler_5EB860, &State_5EACD0);
		inst->AddMethod(0x5ca, &Handler_5EB860, &State_5ED850);
		inst->AddMethod(0x5cb, &Handler_5EB860, &State_5ED880);
		inst->AddMethod(0x5cc, &Handler_5EB860, &State_5EAEC0);
		inst->AddMethod(0x5cd, &Handler_5EB860, &State_5EAFA0);
		inst->AddMethod(0x5ce, &Handler_5EB860, &State_5EB080);
		inst->AddMethod(0x5cf, &Handler_5EB860, &State_5EB120);
		inst->AddMethod(0x5d0, &Handler_5EB860, &State_5EB140);
		inst->AddMethod(0x5d1, &Handler_5EB860, &State_5EDE80);
		inst->AddMethod(0x5d2, &Handler_5EB860, &State_5EDEB0);
		inst->AddMethod(0x5d3, &Handler_5EB860, &State_5EEC60);
		inst->AddMethod(0x5d4, &Handler_5EB860, &State_5EECD0);
		inst->AddMethod(0x5d5, &Handler_5EB860, &State_5EED40);
		inst->AddMethod(0x5d6, &Handler_5EB860, &State_5EB400);
		inst->AddMethod(0x5d7, &Handler_5EB860, &State_5EEDB0);
		inst->AddLocal(&Handler_5EA740, nullptr);  // type 0
		inst->AddLocal(&Handler_5EA7B0, nullptr);  // type 0
		//  Handler_5EB860 locals 0..24 (ctor @0x5EF298..:
		//  tEntity, tEntity, tINTEGER, tTRUTH, tINTEGER,
		//  tEntity, tVECTOR, GlobalScriptsArray[255],
		//  tINTEGER x6, tTRUTH, tINTEGER x3, tEntity,
		//  tNUMBER, tEntity, tNUMBER, tEntity, tNUMBER,
		//  tNUMBER).
		inst->AddLocal(&Handler_5EB860, tEntity);
		inst->AddLocal(&Handler_5EB860, tEntity);
		inst->AddLocal(&Handler_5EB860, tINTEGER);
		inst->AddLocal(&Handler_5EB860, tTRUTH);
		inst->AddLocal(&Handler_5EB860, tINTEGER);
		inst->AddLocal(&Handler_5EB860, tEntity);
		inst->AddLocal(&Handler_5EB860, tVECTOR);
		inst->AddLocal(&Handler_5EB860, (DataType*)GlobalScriptsArray[255]);
		inst->AddLocal(&Handler_5EB860, tINTEGER);
		inst->AddLocal(&Handler_5EB860, tINTEGER);
		inst->AddLocal(&Handler_5EB860, tINTEGER);
		inst->AddLocal(&Handler_5EB860, tINTEGER);
		inst->AddLocal(&Handler_5EB860, tINTEGER);
		inst->AddLocal(&Handler_5EB860, tINTEGER);
		inst->AddLocal(&Handler_5EB860, tTRUTH);
		inst->AddLocal(&Handler_5EB860, tINTEGER);
		inst->AddLocal(&Handler_5EB860, tINTEGER);
		inst->AddLocal(&Handler_5EB860, tINTEGER);
		inst->AddLocal(&Handler_5EB860, tEntity);
		inst->AddLocal(&Handler_5EB860, tNUMBER);
		inst->AddLocal(&Handler_5EB860, tEntity);
		inst->AddLocal(&Handler_5EB860, tNUMBER);
		inst->AddLocal(&Handler_5EB860, tEntity);
		inst->AddLocal(&Handler_5EB860, tNUMBER);
		inst->AddLocal(&Handler_5EB860, tNUMBER);
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_sound_ctrl::Create();
