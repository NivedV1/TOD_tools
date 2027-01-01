class trailer_ctrl : public Scriptbaked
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

	//  Purpose: poll a Node*-valued property (@0x86A6A0
	//  GetScriptEntityPropertyValue) and return it as a Node*.
	static Node* PollPropNode_86A6A0(Node* node, int propertyId)
	{
		uint32_t word = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyId, (uint8_t*)&word);
		return (Node*)(uintptr_t)word;
	}

	//  Purpose: raw list(entity) element read for
	//  Handler_7D9F80's Cache params+0x3F0 list sweep
	//  (target_ctrl EntityListElemWord precedent): buffer =
	//  [[storage+4]+4], element = buffer + elemSize*index*4
	//  bytes (GlobalScriptsArray[65] type +0x24 elem size).
	static uint32_t EntityListElemWord(uint32_t storageWord, int index)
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

	//  Purpose: Model::SetActiveTextureSet (@0x884150) body
	//  replicated for Handler_7D9F80: the complete Model type
	//  is not visible in the ScriptDatabase TU (only the
	//  Scene.h forward declaration), so the native method --
	//  if changed, StoreProperty(11, &old, tINTEGER), store
	//  the new set, set m_Id._3 (Model.cpp) -- is reproduced
	//  against the Model layout slot at +0x64 (Model.h
	//  m_ActiveTextureSet, between the +0x60 folder pointer
	//  and field_68). Documented deviation: raw-offset store
	//  instead of a Model* method call.
	static void SetActiveTextureSet_884150(Node* node, unsigned int set)
	{
		if (!node)
			return;
		uint16_t* slot = (uint16_t*)((char*)node + 0x64);
		if (*slot != set)
		{
			node->StoreProperty(11, slot, tINTEGER);
			*slot = (uint16_t)set;
			node->m_Id._3 = true;
		}
	}

	//  Purpose: script-local helper @0x7D7DB0 (cdecl
	//  (thread, outVec3); called by State_7DA340 and by
	//  Helper_7D8080, objdump): A = world position of the
	//  params+0x50 node (@88CA80, fetched twice natively --
	//  the duplicate fetch is collapsed here, it has no side
	//  effect), B = world position of the params+0x54 node;
	//  out[i] = B[i] - A[i] * 0.5 ([0x9B37C8]) for i in 0..2,
	//  stored only when no saved callstack ref is set at the
	//  end (native checks [thread+0x3C] after the float work).
	//  Null guards are port-side.
	static void Helper_7D7DB0(ScriptThread* thread, float* out3)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out3)
			return;
		float a[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		float b[4] = {0.0f, 0.0f, 0.0f, 0.0f};
		if (Node* na = ParamNode(node, 0x50))
		{
			Vector4f wa;
			na->GetWorldPos(wa);
			const float* af = (const float*)&wa;
			for (int i = 0; i < 3; ++i)
				a[i] = af[i];
		}
		if (Node* nb = ParamNode(node, 0x54))
		{
			Vector4f wb;
			nb->GetWorldPos(wb);
			const float* bf = (const float*)&wb;
			for (int i = 0; i < 3; ++i)
				b[i] = bf[i];
		}
		float result[3];
		for (int i = 0; i < 3; ++i)
			result[i] = b[i] - a[i] * 0.5f;
		if (thread && !thread->HasCallStackRef())
		{
			out3[0] = result[0];
			out3[1] = result[1];
			out3[2] = result[2];
		}
	}

	//  Purpose: script-local helper @0x7D98A0 (cdecl
	//  (thread, 0); called by State_7D9D10, objdump): finds
	//  the trailer sub-nodes on this node with FindNode_Impl
	//  (@88EB60), journalling _86B4B0(id) and storing into
	//  params after each find, bailing to the plain ret when
	//  a saved callstack ref appears: Mainbody/0x19/+0xB4,
	//  SpecialPivot_02/0x14/+0xA0, SpecialPivot_03/0x15/+0xA4,
	//  Wheel_Left_02/0x8/+0x50, Wheel_Right_02/0x9/+0x54,
	//  Wheel_Left_01/0xA/+0x58, Wheel_Right_01/0xB/+0x5C,
	//  TrailerProbe/0x1C/+0xD8. When the probe node is
	//  non-null: TriggerScript(0x3A, 0x3A, {this}) on it,
	//  gated; CallPropertySetter (@86A6C0) 0xF3 = 5.0f
	//  ([0x9BBEC8]) and 0x10E = -1.0f ([0x9B3364]) on it,
	//  zero the float at probe+0xF0 (raw native store),
	//  gated, then copy Common params+0xBC word into
	//  probe+0xE8 (raw native store), gated. Then finds
	//  Probe_Update_Ctrl on the scene node (GetScene
	//  @88C570 -> FindNode_Impl), journals 0x1D into
	//  params+0xDC, gated; finds KapowGroundPlacement on
	//  this node, reads GetPos (@483620) of it and of the
	//  params+0x50 wheel node, journals 0x18, stores
	//  groundY - wheelY into params+0xB0 (float), and when
	//  no saved callstack ref is set calls
	//  SetUserType(2) (@48F3A0) on this node. Null guards
	//  are port-side (native dereferences unchecked).
	static void Helper_7D98A0(ScriptThread* thread, int)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
			return;
		uint32_t* params = node->m_Parameters;

		auto findStore = [&](const char* name, int journal, int offset) -> bool {
			int found[2] = {0, (int)name};
			node->FindNode_Impl(found);
			node->_86B4B0(journal);
			params[offset / sizeof(uint32_t)] = (uint32_t)found[0];
			return !thread->HasCallStackRef();
		};

		if (!findStore("Mainbody", 0x19, 0xB4))
			return;
		if (!findStore("SpecialPivot_02", 0x14, 0xA0))
			return;
		if (!findStore("SpecialPivot_03", 0x15, 0xA4))
			return;
		if (!findStore("Wheel_Left_02", 0x8, 0x50))
			return;
		if (!findStore("Wheel_Right_02", 0x9, 0x54))
			return;
		if (!findStore("Wheel_Left_01", 0xA, 0x58))
			return;
		if (!findStore("Wheel_Right_01", 0xB, 0x5C))
			return;
		if (!findStore("TrailerProbe", 0x1C, 0xD8))
			return;

		if (params[0xD8 / sizeof(uint32_t)] != 0)
		{
			Node* probe = ParamNode(node, 0xD8);
			if (probe)
			{
				uint32_t buf = (uint32_t)(uintptr_t)node;
				probe->TriggerScript(0x3a, 0x3a, (const uint8_t*)&buf);
			}
			if (thread->HasCallStackRef())
				return;
			if (probe)
			{
				float five = 5.0f;
				probe->CallPropertySetter(0xF3, &five);
				float minusOne = -1.0f;
				probe->CallPropertySetter(0x10E, &minusOne);
				*(float*)((char*)probe + 0xF0) = 0.0f;
			}
			if (thread->HasCallStackRef())
				return;
			if (probe && CommonScriptNode && CommonScriptNode->m_Parameters)
				*(uint32_t*)((char*)probe + 0xE8) =
					CommonScriptNode->m_Parameters[0xBC / sizeof(uint32_t)];
			if (thread->HasCallStackRef())
				return;
		}

		{
			int found[2] = {0, (int)"Probe_Update_Ctrl"};
			Node* sceneNode = (Node*)node->GetScene();
			if (sceneNode)
				sceneNode->FindNode_Impl(found);
			node->_86B4B0(0x1D);
			params[0xDC / sizeof(uint32_t)] = (uint32_t)found[0];
			if (thread->HasCallStackRef())
				return;
		}

		{
			int found[2] = {0, (int)"KapowGroundPlacement"};
			node->FindNode_Impl(found);
			Vector4f groundPos;
			Node* groundNode = (Node*)(uintptr_t)(uint32_t)found[0];
			if (groundNode)
				groundNode->GetPos(groundPos);
			Vector4f wheelPos;
			if (Node* wheelNode = ParamNode(node, 0x50))
				wheelNode->GetPos(wheelPos);
			node->_86B4B0(0x18);
			const float* gf = (const float*)&groundPos;
			const float* wf = (const float*)&wheelPos;
			*(float*)&params[0xB0 / sizeof(uint32_t)] = gf[1] - wf[1];
			if (!thread->HasCallStackRef())
				node->SetUserType(2);
		}
	}

	//  Purpose: documented structural skeleton of the very
	//  large script-local helper @0x7D8080 (cdecl
	//  (thread, outWord); called only by State_7D9EC0,
	//  objdump @0x7D8080-@0x7D989D, ~1340 instructions).
	//  Decoded and retained here: the four entry SetOrient
	//  (@88DB20) calls copying the params+0xB8 vec4 onto the
	//  params+0x50/+0x58 nodes and the params+0xC8 vec4 onto
	//  the params+0x54/+0x5C nodes. The remaining native body
	//  (branch on params+0x90 with property polls 0xF5/0x15,
	//  world-pos/orient conversions, the contact loop over
	//  @88CD30, the sin/cos tilt via @4659A0/@465AA0, a
	//  Helper_7D7DB0 offset stage, and the trailing
	//  SendScript -2/-4 sends, all gated on [thread+0x3C]
	//  exits to @7D9893) is NOT decoded line-by-line in this
	//  pass; the skeleton preserves the observable out-word
	//  contract instead -- native writes *out = 1 only on
	//  its completion path (@7D9886) and every gated early
	//  exit leaves *out unchanged (State_7D9EC0 seeds it
	//  with the thread pointer word, so its result is 1 on
	//  either path). Null guards are port-side.
	static void Helper_7D8080(ScriptThread* thread, uint32_t* out)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !out)
			return;
		uint32_t* params = node->m_Parameters;
		auto setOrientFromParams = [&](int nodeOffset, int vecOffset) {
			Node* target = ParamNode(node, nodeOffset);
			if (!target)
				return;
			float vec[4];
			for (int i = 0; i < 4; ++i)
				vec[i] = *(float*)&params[(vecOffset + i * 4) / sizeof(uint32_t)];
			target->SetOrient(*reinterpret_cast<Orientation*>(vec));
		};
		setOrientFromParams(0x50, 0xB8);
		setOrientFromParams(0x54, 0xC8);
		setOrientFromParams(0x58, 0xB8);
		setOrientFromParams(0x5C, 0xC8);
		if (thread && !thread->HasCallStackRef())
			*out = 1;
	}

	//  Purpose: sleep thread handler @0x7D7B60 (thread
	//  handler for method 0x11E and the 0x1A6 first
	//  registration; objdump): state 0 writes state 1 and
	//  sleeps -1.0 s (SetSleepTime @48F2E0); states 1/2 gate
	//  pop(2) -- only a result of 1 returns quietly, every
	//  other path pops the callstack with no decrement.
	static void Handler_7D7B60(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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
				if (thread->PopFromStackAndSetCurrent(2) == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: sleep thread handler @0x7D7BD0 (field_60
	//  transition target and thread handler for methods
	//  0xD7/0x15B/0x1A6 third registration; objdump):
	//  identical shape to Handler_7D7B60.
	static void Handler_7D7BD0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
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
				if (thread->PopFromStackAndSetCurrent(2) == 1)
					return;
			}
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: park thread handler @0x7D9C90 (field_60;
	//  thread handler for methods 0x13A/0x13B/0x13C/0x161;
	//  objdump): AdjustStackSize(1) on state 0, states 1/2
	//  gate pop(2) with a one-slot decrement on the -1/default
	//  pop paths, park epilogue (state 1, Sleeping set /
	//  SleepRealTime clear, GetSceneTime, deadline -1).
	static void Handler_7D9C90(ScriptThread* thread)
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

	//  Purpose: Adjust+sleep thread handler @0x7D9E60
	//  (thread handler for methods 0x182/0x1A6 second
	//  registration/0x1AA; objdump): state 0 Adjust(1), sets
	//  state 1 and sleeps -1.0 s; states 1/2 gate pop(2)
	//  with a one-slot decrement on -1 and on every other
	//  fallthrough pop path; default pops with decrement.
	static void Handler_7D9E60(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(1);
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
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
				if (result == 1)
					return;
			}
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;

		default:
			thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: trailer-setup thread/local handler
	//  @0x7D9F80 (tEntity local; transition target stored
	//  by method 0x182's state, jump table @7DA328,
	//  objdump): state 0 Adjust(1), SetOrient {0,1,0,0} on
	//  the params+0xA0/+0xA4 (SpecialPivot) nodes,
	//  SetActiveTextureSet(1) (@884150) on this node, then
	//  reads element 27 of the Cache params+0x3F0 entity
	//  list (journaled 0xDC on Cache) into local slot 0;
	//  non-null: TriggerGlobalScript(0xF6) on it with
	//  {worldPos(params+0xB4), worldOrient(params+0xB4)},
	//  gated pop(1). Second stage (state 2 entry re-enters
	//  at its gate): journals 0xDC on Cache again, element
	//  11 into slot 0 (null -> sleep epilogue),
	//  TriggerGlobalScript(0xF7, {params+0xB4 node}) on it,
	//  gated pop(2). Third stage (state 3 entry at its
	//  gate): target = Cache params+0x254 node -> its
	//  params+0x18 node, journals 0xDC on Cache, re-reads
	//  element 11 and SendScript (-3) to the target with
	//  {this, elem11, params+0xB4 node, 0.0f*2, 1.0f*2,
	//  0.0f*2, -1.0f} (the scaled vec4 tail at
	//  [0x9B70B4..C0] with the fourth word overwritten by
	//  [0x9B3364] -1.0f), gated pop(3). Sleep epilogue:
	//  state 4, SetSleepTime(-1.0f, false). States 4/5 gate
	//  pop(5); every -1 gate result and the default path
	//  decrement the stack size and pop. Null guards are
	//  port-side.
	static void Handler_7D9F80(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node)
			return;
		int result = 0;

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
			goto GATE1;

		case 2:
			goto GATE2;

		case 3:
			goto GATE3;

		case 4:
		case 5:
			goto GATE45;

		default:
			goto POP_EXIT;
		}

		//  State 0 entry.
		{
			thread->AdjustStackSize(1);
			float orient[4] = {0.0f, 1.0f, 0.0f, 0.0f};
			if (Node* nA0 = ParamNode(node, 0xA0))
				nA0->SetOrient(*reinterpret_cast<Orientation*>(orient));
			if (Node* nA4 = ParamNode(node, 0xA4))
				nA4->SetOrient(*reinterpret_cast<Orientation*>(orient));
			SetActiveTextureSet_884150(node, 1);

			uint32_t listWord = 0;
			if (CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				CacheScriptNode->_86B4B0(0xDC);
				listWord = CacheScriptNode->m_Parameters[0x3F0 / sizeof(uint32_t)];
			}
			const uint32_t elem27 = EntityListElemWord(listWord, 27);
			thread->CurrentLocalSlot(0) = (int)elem27;
			if (elem27 != 0)
			{
				Node* pB4 = ParamNode(node, 0xB4);
				Vector4f worldPos;
				int worldQuat[4] = {0, 0, 0, 0};
				if (pB4)
				{
					pB4->GetWorldPos(worldPos);
					pB4->GetWorldOrient(worldQuat);
				}
				const float* wf = (const float*)&worldPos;
				uint32_t buf[7];
				buf[0] = *(const uint32_t*)&wf[0];
				buf[1] = *(const uint32_t*)&wf[1];
				buf[2] = *(const uint32_t*)&wf[2];
				buf[3] = (uint32_t)worldQuat[0];
				buf[4] = (uint32_t)worldQuat[1];
				buf[5] = (uint32_t)worldQuat[2];
				buf[6] = (uint32_t)worldQuat[3];
				Node* elemNode = (Node*)(uintptr_t)elem27;
				if (elemNode)
					elemNode->TriggerGlobalScript(0xF6, buf);
				goto GATE1;
			}
		}

	SECOND:
		{
			uint32_t listWord = 0;
			if (CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				CacheScriptNode->_86B4B0(0xDC);
				listWord = CacheScriptNode->m_Parameters[0x3F0 / sizeof(uint32_t)];
			}
			const uint32_t elem11 = EntityListElemWord(listWord, 11);
			thread->CurrentLocalSlot(0) = (int)elem11;
			if (elem11 == 0)
				goto EPILOGUE;
			uint32_t buf[1] = {(uint32_t)(uintptr_t)ParamNode(node, 0xB4)};
			Node* elemNode = (Node*)(uintptr_t)elem11;
			if (elemNode)
				elemNode->TriggerGlobalScript(0xF7, buf);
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

		//  Third stage.
		{
			Node* cache254 = (CacheScriptNode && CacheScriptNode->m_Parameters)
				? ParamNode(CacheScriptNode, 0x254)
				: nullptr;
			Node* target = cache254 ? ParamNode(cache254, 0x18) : nullptr;
			uint32_t listWord = 0;
			if (CacheScriptNode && CacheScriptNode->m_Parameters)
			{
				CacheScriptNode->_86B4B0(0xDC);
				listWord = CacheScriptNode->m_Parameters[0x3F0 / sizeof(uint32_t)];
			}
			const uint32_t elem11 = EntityListElemWord(listWord, 11);
			const float scaled0 = 0.0f * 2.0f;
			const float scaled1 = 1.0f * 2.0f;
			uint32_t buf[7];
			buf[0] = (uint32_t)(uintptr_t)node;
			buf[1] = elem11;
			buf[2] = (uint32_t)(uintptr_t)ParamNode(node, 0xB4);
			buf[3] = *(const uint32_t*)&scaled0;
			buf[4] = *(const uint32_t*)&scaled1;
			buf[5] = *(const uint32_t*)&scaled0;
			const float minusOne = -1.0f;
			buf[6] = *(const uint32_t*)&minusOne;
			SendScript(target, -3, buf);
		}

	GATE3:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(3);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	EPILOGUE:
		thread->GetCurrentStackElement()->m_Current = 4;
		thread->SetSleepTime(-1.0f, false);
		return;

	GATE1:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(1);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}
		goto SECOND;

	GATE45:
		if (thread->HasCallStackRef())
		{
			result = thread->PopFromStackAndSetCurrent(5);
			if (result == -1)
				goto POP_EXIT;
			if (result == 1)
				return;
		}

	POP_EXIT:
		thread->DecrementStackSize();
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0xD7 (@0x7D7CA0,
	//  objdump): when params+0x8C is non-null, forwards an
	//  11-word buffer {args[0..3], 0, 0, 0 ([0x9B7084..8C]
	//  zero vec), args[7..10]} to that node via
	//  TriggerGlobalScript(0xD7) (@86A340). Ends with
	//  DecreaseStateMessageCount.
	static void State_7D7CA0(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread && args &&
		    ParamWord(node, 0x8C) != 0)
		{
			const uint32_t* argWords = (const uint32_t*)args;
			uint32_t buf[11] = {
				argWords[0], argWords[1], argWords[2], argWords[3],
				0, 0, 0,
				argWords[7], argWords[8], argWords[9], argWords[10],
			};
			if (Node* target = ParamNode(node, 0x8C))
				target->TriggerGlobalScript(0xD7, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x7D9C60,
	//  objdump): installs the Handler_7D7B60 -> Handler_7D7BD0
	//  transition pair (@0x48CDF0, field_4=-1) on the current
	//  node with dummy GlobalScriptsArray[404] ([0xA3BDF4]).
	//  Ends with DecreaseStateMessageCount.
	static void State_7D9C60(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7D7B60, -1, &Handler_7D7BD0,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[404]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x7D9D10,
	//  objdump): runs Helper_7D98A0 (find/store the trailer
	//  sub-nodes), then, when no saved callstack ref is set,
	//  installs the Handler_7D9C90 -> Handler_7D7BD0 pair
	//  (@0x48CE10, field_4=0) with dummy GlobalScriptsArray
	//  [404]. Ends with DecreaseStateMessageCount.
	static void State_7D9D10(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		Helper_7D98A0(thread, 0);
		if (thread && !thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_7D9C90, 0, &Handler_7D7BD0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[404]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x7D9D50,
	//  objdump): zeroes current local slot 0
	//  ([[thread+8]+4][CurrentLocalOffset]) and tail-
	//  Decreases (jmp @48CD50).
	static void State_7D9D50(ScriptThread* thread, void*)
	{
		if (thread)
			thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x7D9D70,
	//  objdump): identical to State_7D9D50 -- zeroes current
	//  local slot 0, then the DecreaseStateMessageCount tail.
	static void State_7D9D70(ScriptThread* thread, void*)
	{
		if (thread)
			thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x7D9D90,
	//  objdump): refreshes the params+0x10/+0x50/+0x8C node
	//  words through ClearNodePairIfTaggedForUnload
	//  (@629490) under the Common node (journals 2/8/0x11 on
	//  this node, bailing to the Decrease tail when a saved
	//  callstack ref appears after a store).
	//  Ends with DecreaseStateMessageCount.
	static void State_7D9D90(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* params = node->m_Parameters;
			auto refreshPair = [&](int offset, int journal) {
				uint32_t pair[2] = {0, params[offset / sizeof(uint32_t)]};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
				node->_86B4B0(journal);
				params[offset / sizeof(uint32_t)] = pair[0];
			};

			refreshPair(0x10, 2);
			if (!thread->HasCallStackRef())
			{
				refreshPair(0x50, 8);
				if (!thread->HasCallStackRef())
					refreshPair(0x8C, 0x11);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x15B (@0x7D7C40,
	//  objdump): when params+0xD8 is non-null, sends
	//  TriggerGlobalScript(0x1A4, {this node}) (@86A340) to
	//  the params+0xDC node, bailing to the Decrease tail
	//  when a saved callstack ref is set; otherwise installs
	//  the Handler_7D7BD0 -> Handler_7D7B60 pair (@0x48CDF0,
	//  field_4=-1) with dummy GlobalScriptsArray[404].
	//  Ends with DecreaseStateMessageCount.
	static void State_7D7C40(ScriptThread* thread, void*)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && thread)
		{
			uint32_t* params = node->m_Parameters;
			if (params[0xD8 / sizeof(uint32_t)] != 0)
			{
				uint32_t buf = (uint32_t)(uintptr_t)node;
				if (Node* target = ParamNode(node, 0xDC))
					target->TriggerGlobalScript(0x1A4, &buf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
			thread->StoreMethodInformation(&Handler_7D7BD0, -1, &Handler_7D7B60,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[404]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x182 (@0x7DA820,
	//  objdump): installs the Handler_7D9E60 ->
	//  Handler_7D9F80 transition pair (@0x48CDF0, field_4=-1)
	//  on the current node with dummy GlobalScriptsArray
	//  [404]. Ends with DecreaseStateMessageCount.
	static void State_7DA820(ScriptThread* thread, void*)
	{
		thread->StoreMethodInformation(&Handler_7D9E60, -1, &Handler_7D9F80,
		                               ScriptThread::CurrentScriptNode,
		                               (Scriptbaked*)GlobalScriptsArray[404]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A6, first
	//  registration (@0x7D7BB0, objdump): *args = 0, then the
	//  DecreaseStateMessageCount tail. Null guard on args is
	//  port-side.
	static void State_7D7BB0(ScriptThread* thread, void* args)
	{
		if (args)
			*(int*)args = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A6, third
	//  registration (@0x7D7C20, objdump): identical to
	//  State_7D7BB0 -- *args = 0, then the Decrease tail.
	static void State_7D7C20(ScriptThread* thread, void* args)
	{
		if (args)
			*(int*)args = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A6, second
	//  registration (@0x7D9EC0, objdump): zeroes current
	//  local slot 0, runs Helper_7D8080 (skeleton, above) on
	//  a tmp word seeded with the thread pointer value
	//  (native reuses the thread argument slot as the tmp
	//  storage), then *args = (tmp != 0). Ends with
	//  DecreaseStateMessageCount.
	static void State_7D9EC0(ScriptThread* thread, void* args)
	{
		if (thread)
			thread->CurrentLocalSlot(0) = 0;
		uint32_t tmp = (uint32_t)(uintptr_t)thread;
		Helper_7D8080(thread, &tmp);
		if (args)
			*(int*)args = (tmp != 0) ? 1 : 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A7 (@0x7DA340,
	//  objdump): journals 0x11, params+0x8C = args[0]; polls
	//  property 0xF5 (@86A6A0) on that node for a node, polls
	//  property 0x15 (@869E80) on it, SetWorldPos (@88E600)
	//  this node to that node's world position; gated pair
	//  of TriggerScript(0x3A, 0x3A) (@86A2B0) sends swapping
	//  this node and the params+0x8C node in the one-word
	//  buffer; gated. Journals 0x12, params+0x90 = 0,
	//  GetWorldPos into params+0x6C (journal 0xD); gated.
	//  Runs Helper_7D7DB0 into a vec3, journals 0xC into
	//  params+0x60, gated; journals 0xE copying params+0x60
	//  to params+0x78; journals 0xF and stores
	//  |params+0x60 - params+0x6C| into params+0x84; when
	//  params+0xD8 is non-null, TriggerGlobalScript(0x1A5,
	//  {this node}) on the params+0xDC node, gated; installs
	//  the Handler_7D7BD0 -> Handler_7D9E60 pair (@0x48CE10,
	//  field_4=0) with dummy GlobalScriptsArray[404].
	//  Ends with DecreaseStateMessageCount.
	static void State_7DA340(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;

		node->_86B4B0(0x11);
		params[0x8C / sizeof(uint32_t)] = args ? *(const uint32_t*)args : 0;

		Node* pollNode = PollPropNode_86A6A0(ParamNode(node, 0x8C), 0xF5);
		uint32_t pollWord = 0;
		PollWord_869E80(pollNode, 0x15, pollWord);
		Node* posNode = (Node*)(uintptr_t)pollWord;

		Vector4f worldPos;
		int worldPosWords[4] = {0, 0, 0, 0};
		if (posNode)
		{
			posNode->GetWorldPos(worldPos);
			const float* wf = (const float*)&worldPos;
			worldPosWords[0] = *(const int*)&wf[0];
			worldPosWords[1] = *(const int*)&wf[1];
			worldPosWords[2] = *(const int*)&wf[2];
		}
		node->SetWorldPos(worldPosWords);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			uint32_t buf = (uint32_t)(uintptr_t)node;
			if (Node* target = ParamNode(node, 0x8C))
				target->TriggerScript(0x3a, 0x3a, (const uint8_t*)&buf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t buf = params[0x8C / sizeof(uint32_t)];
			node->TriggerScript(0x3a, 0x3a, (const uint8_t*)&buf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0x12);
		params[0x90 / sizeof(uint32_t)] = 0;
		Vector4f selfPos;
		node->GetWorldPos(selfPos);
		node->_86B4B0(0xD);
		{
			const float* sf = (const float*)&selfPos;
			params[0x6C / sizeof(uint32_t)] = *(const uint32_t*)&sf[0];
			params[0x70 / sizeof(uint32_t)] = *(const uint32_t*)&sf[1];
			params[0x74 / sizeof(uint32_t)] = *(const uint32_t*)&sf[2];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		ScriptThread::CurrentScriptNode = node;
		float helperVec[3] = {0.0f, 0.0f, 0.0f};
		Helper_7D7DB0(thread, helperVec);
		node->_86B4B0(0xC);
		params[0x60 / sizeof(uint32_t)] = *(const uint32_t*)&helperVec[0];
		params[0x64 / sizeof(uint32_t)] = *(const uint32_t*)&helperVec[1];
		params[0x68 / sizeof(uint32_t)] = *(const uint32_t*)&helperVec[2];
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xE);
		params[0x78 / sizeof(uint32_t)] = params[0x60 / sizeof(uint32_t)];
		params[0x7C / sizeof(uint32_t)] = params[0x64 / sizeof(uint32_t)];
		params[0x80 / sizeof(uint32_t)] = params[0x68 / sizeof(uint32_t)];

		node->_86B4B0(0xF);
		{
			const float dx = *(float*)&params[0x6C / sizeof(uint32_t)] -
			                 *(float*)&params[0x60 / sizeof(uint32_t)];
			const float dy = *(float*)&params[0x70 / sizeof(uint32_t)] -
			                 *(float*)&params[0x64 / sizeof(uint32_t)];
			const float dz = *(float*)&params[0x74 / sizeof(uint32_t)] -
			                 *(float*)&params[0x68 / sizeof(uint32_t)];
			*(float*)&params[0x84 / sizeof(uint32_t)] =
				sqrtf(dx * dx + dy * dy + dz * dz);
		}

		if (params[0xD8 / sizeof(uint32_t)] != 0)
		{
			uint32_t buf = (uint32_t)(uintptr_t)node;
			if (Node* target = ParamNode(node, 0xDC))
				target->TriggerGlobalScript(0x1A5, &buf);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		thread->StoreMethodInformation(&Handler_7D7BD0, 0, &Handler_7D9E60,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[404]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A8 (@0x7DA630,
	//  objdump): journals 0x11, params+0x8C = args[0];
	//  journals 0x12, params+0x90 = 1, SetWorldPos
	//  (@88E600) this node to vec {args[1], args[2],
	//  args[3]}; gated. GetWorldPos into params+0x6C
	//  (journal 0xD); gated. Journals 0xF and stores
	//  |params+0x6C - params+0x60| into params+0x84;
	//  installs the Handler_7D7BD0 -> Handler_7D9E60 pair
	//  (@0x48CE10, field_4=0) with dummy
	//  GlobalScriptsArray[404]. Ends with
	//  DecreaseStateMessageCount.
	static void State_7DA630(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* params = node->m_Parameters;
		const uint32_t* argWords = (const uint32_t*)args;

		node->_86B4B0(0x11);
		params[0x8C / sizeof(uint32_t)] = args ? argWords[0] : 0;
		node->_86B4B0(0x12);
		params[0x90 / sizeof(uint32_t)] = 1;

		int worldPosWords[4] = {
			args ? (int)argWords[1] : 0,
			args ? (int)argWords[2] : 0,
			args ? (int)argWords[3] : 0,
			0,
		};
		node->SetWorldPos(worldPosWords);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Vector4f selfPos;
		node->GetWorldPos(selfPos);
		node->_86B4B0(0xD);
		{
			const float* sf = (const float*)&selfPos;
			params[0x6C / sizeof(uint32_t)] = *(const uint32_t*)&sf[0];
			params[0x70 / sizeof(uint32_t)] = *(const uint32_t*)&sf[1];
			params[0x74 / sizeof(uint32_t)] = *(const uint32_t*)&sf[2];
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(0xF);
		{
			const float dx = *(float*)&params[0x6C / sizeof(uint32_t)] -
			                 *(float*)&params[0x60 / sizeof(uint32_t)];
			const float dy = *(float*)&params[0x70 / sizeof(uint32_t)] -
			                 *(float*)&params[0x64 / sizeof(uint32_t)];
			const float dz = *(float*)&params[0x74 / sizeof(uint32_t)] -
			                 *(float*)&params[0x68 / sizeof(uint32_t)];
			*(float*)&params[0x84 / sizeof(uint32_t)] =
				sqrtf(dx * dx + dy * dy + dz * dz);
		}

		thread->StoreMethodInformation(&Handler_7D7BD0, 0, &Handler_7D9E60,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[404]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A9 (@0x7D7D70,
	//  objdump): journals 0x11, params+0x8C = args[0];
	//  journals 0x12, params+0x90 = 1. Ends with the
	//  DecreaseStateMessageCount tail.
	static void State_7D7D70(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0x11);
			node->m_Parameters[0x8C / sizeof(uint32_t)] =
				args ? *(const uint32_t*)args : 0;
			node->_86B4B0(0x12);
			node->m_Parameters[0x90 / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1AA (@0x7D9F10,
	//  objdump): journals 0x1A and copies args[0..3] into
	//  params+0xB8 vec4; journals 0x1B and copies
	//  args[4..7] into params+0xC8 vec4. Ends with the
	//  DecreaseStateMessageCount tail.
	static void State_7D9F10(ScriptThread* thread, void* args)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* params = node->m_Parameters;
			const uint32_t* argWords = (const uint32_t*)args;
			node->_86B4B0(0x1A);
			if (args)
			{
				params[0xB8 / sizeof(uint32_t)] = argWords[0];
				params[0xBC / sizeof(uint32_t)] = argWords[1];
				params[0xC0 / sizeof(uint32_t)] = argWords[2];
				params[0xC4 / sizeof(uint32_t)] = argWords[3];
			}
			node->_86B4B0(0x1B);
			if (args)
			{
				params[0xC8 / sizeof(uint32_t)] = argWords[4];
				params[0xCC / sizeof(uint32_t)] = argWords[5];
				params[0xD0 / sizeof(uint32_t)] = argWords[6];
				params[0xD4 / sizeof(uint32_t)] = argWords[7];
			}
		}
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("trailer_ctrl", "Model", false, true);

		inst->AddMember(0x373, (char*)"6", 0);
		inst->AddMember(0x36e, (char*)"6", 0);
		inst->AddMember(0x63e, nullptr, 0);
		inst->AddMember(0x6d2, nullptr, 0);
		inst->AddMember(0x6d3, (char*)"0.000000 0.000000 1.000000 0.000000", 0);
		inst->AddMember(0x6d4, nullptr, 0);
		inst->AddMember(0x6d5, nullptr, 0);
		inst->AddMember(0x6d6, nullptr, 0);
		inst->AddMember(0x6d7, nullptr, 0);
		inst->AddMember(0x6d8, nullptr, 0);
		inst->AddMember(0x6d9, nullptr, 0);
		inst->AddMember(0x6da, nullptr, 0);
		inst->AddMember(0x6db, nullptr, 0);
		inst->AddMember(0x6dc, nullptr, 0);
		inst->AddMember(0x6dd, nullptr, 0);
		inst->AddMember(0x6de, nullptr, 0);
		inst->AddMember(0x6df, nullptr, 0);
		inst->AddMember(0x6e0, nullptr, 0);
		inst->AddMember(0x6e1, (char*)"true", 0);
		inst->AddMember(0x6e2, nullptr, 0);
		inst->AddMember(0x6e3, nullptr, 0);
		inst->AddMember(0x6e4, nullptr, 0);
		inst->AddMember(0x6e5, (char*)"1.500000", 0);
		inst->AddMember(0x6e6, (char*)"0.000000", 0);
		inst->AddMember(0x6e7, nullptr, 0);
		inst->AddMember(0x6e8, nullptr, 0);
		inst->AddMember(0x6e9, nullptr, 0);
		inst->AddMember(0x6ea, nullptr, 0);
		inst->AddMember(0x6eb, nullptr, 0);
		inst->AddMember(0x6ec, nullptr, 0);
		inst->AddMember(0x6ed, (char*)"false", 0);

		//  *(inst+0x60) = @0x7D9C90 (objdump @0x7DA89B).
		inst->SetField60(&Handler_7D9C90);

		//  Method registrations in Create @0x7DA850 (objdump):
		//  0xD7 (thread @7D7BD0, state @7D7CA0), 0x11E
		//  (@7D7B60/@7D9C60), 0x13A (@7D9C90/@7D9D10), 0x13B
		//  (@7D9C90/@7D9D50), 0x13C (@7D9C90/@7D9D90), 0x15B
		//  (@7D7BD0/@7D7C40), 0x161 (@7D9C90/@7D9D70), 0x182
		//  (@7D9E60/@7DA820), 0x1A6 x3 (@7D7B60/@7D7BB0,
		//  @7D9E60/@7D9EC0, @7D7BD0/@7D7C20), 0x1A7
		//  (@7D7BD0/@7DA340), 0x1A8 (@7D7BD0/@7DA630), 0x1A9
		//  (@7D7BD0/@7D7D70), 0x1AA (@7D9E60/@7D9F10).
		inst->AddMethod(0xd7, &Handler_7D7BD0, &State_7D7CA0);
		inst->AddMethod(0x11e, &Handler_7D7B60, &State_7D9C60);
		inst->AddMethod(0x13a, &Handler_7D9C90, &State_7D9D10);
		inst->AddMethod(0x13b, &Handler_7D9C90, &State_7D9D50);
		inst->AddMethod(0x13c, &Handler_7D9C90, &State_7D9D90);
		inst->AddMethod(0x15b, &Handler_7D7BD0, &State_7D7C40);
		inst->AddMethod(0x161, &Handler_7D9C90, &State_7D9D70);
		inst->AddMethod(0x182, &Handler_7D9E60, &State_7DA820);
		inst->AddMethod(0x1a6, &Handler_7D7B60, &State_7D7BB0);
		inst->AddMethod(0x1a6, &Handler_7D9E60, &State_7D9EC0);
		inst->AddMethod(0x1a6, &Handler_7D7BD0, &State_7D7C20);
		inst->AddMethod(0x1a7, &Handler_7D7BD0, &State_7DA340);
		inst->AddMethod(0x1a8, &Handler_7D7BD0, &State_7DA630);
		inst->AddMethod(0x1a9, &Handler_7D7BD0, &State_7D7D70);
		inst->AddMethod(0x1aa, &Handler_7D9E60, &State_7D9F10);

		//  Local registrations in Create (objdump): (@7D9C90,
		//  tINTEGER [0xA3CEB8]), (@7D7B60, null), (@7D7BD0,
		//  null), (@7D9E60, tINTEGER), (@7D9F80, tEntity
		//  [0xA3CEE0]).
		inst->AddLocal(&Handler_7D9C90, tINTEGER);
		inst->AddLocal(&Handler_7D7B60, nullptr);
		inst->AddLocal(&Handler_7D7BD0, nullptr);
		inst->AddLocal(&Handler_7D9E60, tINTEGER);
		inst->AddLocal(&Handler_7D9F80, tEntity);

		inst->CalculateSize();

		return inst;
	};
};

trailer_ctrl::Create();
