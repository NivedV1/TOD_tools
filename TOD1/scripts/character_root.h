class character_root : public Scriptbaked
{
public:
	static void Trace(const char* label)
	{
		static int logged = 0;
		static const bool enabled = std::getenv("TOD_SCRIPT_TRACE") != nullptr;
		if (enabled && logged < 400)
		{
			++logged;
			LogDump::LogA((char*)label);
		}
	}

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
	static Node* SceneNode(Node* node)
	{
		if (!node)
			return nullptr;
		Entity* const sceneEnt = node->GetScene();
		return sceneEnt ? static_cast<Node*>(sceneEnt) : nullptr;
	}
	static void SendScript(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}
	//  Native 0x869E80 thunk poll (master_mission_ctrl precedent).
	static void PollEntityProp_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && Node::IsLiveRegisteredNode(node) && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}
	//  list(entity) (Global[65]) op7 index-of (repo pp convention
	//  as in master_mission_ctrl's MissionEntityListIndexOf).
	static int EntityListIndexOf(const uint32_t listWord, const uint32_t valueWord)
	{
		if (!listWord)
			return -1;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return -1;
		uint32_t word = listWord;
		uint32_t val = valueWord;
		int idx = -1;
		int* pp[3] = { &idx, (int*)&val, (int*)&word };
		listType->PerformOperation(7, pp);
		return idx;
	}

	//  Native 0x62E110 helper (master_mission_ctrl precedent):
	//  unless CommonScriptNode params[0x88] is set, clear the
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

	//  list(entity) (Global[65]) op5/op10/op3 helpers for the
	//  params[0xD8] walk in State_5C32E0 (repo pp conventions).
	static int EntityListCount(const uint32_t listWord)
	{
		if (!listWord)
			return 0;
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (!listType)
			return 0;
		uint32_t word = listWord;
		int count = 0;
		int* pp[2] = { &count, (int*)&word };
		listType->PerformOperation(5, pp);
		return count;
	}
	static uint32_t EntityListIndexWord(const uint32_t listWord, const int index)
	{
		if (!listWord)
			return 0;
		uint32_t word = listWord;
		uint32_t out = 0;
		int idx = index;
		int* pp[3] = { (int*)&out, &idx, (int*)&word };
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->PerformOperation(10, pp);
		return out;
	}
	static void EntityListClear(const uint32_t listWord)
	{
		if (!listWord)
			return;
		uint32_t word = listWord;
		int* pp[1] = { (int*)&word };
		DataType* const listType = (DataType*)GlobalScriptsArray[65];
		if (listType)
			listType->PerformOperation(3, pp);
	}

	//  Script-local copy of the native 0x62E140 helper
	//  (master_mission_ctrl precedent): bail when target ==
	//  CurrentScriptNode params[0x84], params[0x88] != 0, or
	//  target == 0; else target SetFlags((flags & 0xFFE) | 1).
	//  Purpose: disable the target node unless protected.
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

	//  Purpose: main character thread handler @0x5C3060 (field_60;
	//  thread handler for methods 0x13A/0x13C/0x161/0x1D7/0x1DA/
	//  0x1E7/0x2C7/0x34A/0x42F). Objump @0x5C3060: state 0 adjusts
	//  the stack by 3 (@48E6A0) and falls into the common park
	//  tail (state=1, sleep flags, scene-time read, sleep-until
	//  -1); states 1/2 gate pop(2) (@48E8F0): -1 pops the
	//  callstack with stack-size -= 3, 1 returns; any other state
	//  pops the same way. REA-verified 2026-12-13: this park
	//  shape IS the complete native body (705 pseudocode
	//  units, no further states); the PushToCallStack in
	//  state 0 is the port-side persistence device (see
	//  below) so the player character carries a live script
	//  thread.
	static void Handler_5C3060(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(3);
			//  Persistence: _48A1B0 detaches a fresh thread whose
			//  callstack holds only the field_60 entry
			//  (RunRestAndReset on size<=1); native handlers push
			//  sub-handler entries here. Park on a pushed second
			//  entry for this handler so the thread stays live
			//  for later method dispatch (existing-thread path
			//  matches entries by handler pointer).
			thread->PushToCallStack(&Handler_5C3060, 0, ScriptThread::CurrentScriptNode, nullptr);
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

	// Native 0x5C3DB0 (thread handler for methods
	// 0xD7/0x164/0x167/0x168/0x1CE/0x278/0x2E7/0x2ED/0x30D/
	// 0x31F/0x324/0x32F/0x339/0x36C; AddLocal x15 but frame
	// Adjust(0x19)=25 slots), 29-state dispatcher (REA
	// pseudocode + objdump receivers). Purpose: per-frame
	// character follow/velocity update. State 0: Adjust(25);
	// slots7-9=0, slot10=1.0f, vec4=(0,0,0,1), slots12-14=0,
	// slot15=1.0f; params[0x68]==0 -> state=1 sleep(-1);
	// else LAB_3EED: params[0x48]==0 -> state=3 sleep;
	// LAB_3F36: params[0x7C]==0 -> state=5 sleep; state=7
	// frame-wait. States 3/4 gate4 -> LAB_3F36; 5/6 gate6 ->
	// state7 frame-wait; 7/8 gate8 -> state9 frame-wait;
	// 9/10 gate10: params[0x68]!=0 -> send -20 to physic
	// node, gate11; LAB_4048: marker(0x37), params[0x108]=
	// 10.0f, slot20(timer)=0, slot21= params[0x14]==7?10:5.
	// States 0x19/0x1A gate0x1A: marker(0x3A), params[0x114]
	// =1, fall into common tail. States 0x1B/0x1C gate0x1C
	// into common tail. Common tail: slot22=0; when physic
	// params[0x294] float == 0 and GetPos.y == 0: SetPos
	// {x, params[0x10C]+1.07f, z}; marker(0x2F),
	// params[0xD4] = 1/phys[0x84]; marker(0x32),
	// params[0xE0]=0. params[0xD0]==0 block: token =
	// phys[0x144]; token==0 -> marker(0x37) params[0x108]
	// -= 1 else marker(0x37) params[0x108]=10.0f; clamp
	// params[0x108] to [0,10] (marker(0x37)); re-read token,
	// poll4 on params[0x58] node; token==0||poll4==0||not
	// player -> params[0x100]=1 (marker(0x35); ==8 zeroes
	// it again with marker(0x35)); player+Cache254->0x30
	// params[0xD4]==1 -> GetZeroVector into params[0x48]
	// node params[0x44..4C] (marker(0xB)), params[0x50]=0
	// (marker(0xC)), phys[0x24]=0 (marker(0)); the
	// params[0x120] < slot21 && phys294==0 velocity block
	// (GetVelocity on params[0x48] AnimLayer, zero-vector
	// compares, marker(3D) count++, sends -19/-21 to
	// physic node when parent != player && params[0x48]
	// params[0xA8/A4] set / phys[0x28]!=0, gates 0xD/0xE,
	// Helper_5C1590, gate 0x15; marker(0x36) params[0x104]
	// set/clear paths); params[0x100]!=0 -> slot22=1,
	// params[0xA0]==0 -> marker(0x24), params[0xA0]=1,
	// _86A250(0x44,null) on phys[0x1F0] node, gate 0x10;
	// marker(0x3D), params[0x120]=0, Helper_5C1C90, gate
	// 0x11. Else (token/poll4/player all set): marker(0x24),
	// params[0xA0]=1, poll4 on params[0x58], poll0xF5 on its
	// result, Trigger0x1E6 on that result, gate 0xC,
	// slot22=1. Then params[0x44]!=0 && count(params[0xA8])
	// >0 (marker(0x26)): slot22=1, poll0x28 on this node,
	// slot23(float)=params[0x44]*TimePassed+poll clamped
	// [0,1] (out-of-range -> marker(0xD), params[0x44]=0),
	// slot24=0 loop over params[0xA8] (marker(0x26), Cache
	// [0xFC] HasPropertyId on this node, setter0x28(slot23)
	// when set); params[0x44]==0 -> Trigger0x167 {0} on
	// this node, gate 0x12. slot20 += TimePassed; params
	// [0x14]==7 || slot20 > 1: GetOrient normalize ->
	// SetOrient on this node, slot20=0. params[0x14]==7:
	// slot22==0 -> send -12 to physic, gate 0x15. Else
	// slot22==0: send -12 to physic, gate 0x13,
	// Helper_5C1590, gate 0x14, marker(0x3A),
	// params[0x114]=0. params[0x11C]!=0: scene
	// TriggerScript(0x46,0x4B,{1}), gate 0x16. params[0x114]
	// ==0: params[0x110]==params[0x10C] (float bits) ->
	// state=0x17 sleep(0.1f); else state=0x19 (LAB_40A8).
	// Else state=0x1B. Frame-wait tail. Pop tail:
	// StackSize -= 0x19, PopFromCallstack. Mid-tail gate
	// entries (0xC..0x16) are bottom labels jumping to
	// their continuation points.
	static void Handler_5C3DB0(ScriptThread* thread)
	{
		Node* const node = thread->CurrentCallStackNode();
		const int state = thread->CurrentStackState();
		Vector4f vec(0.0f, 0.0f, 0.0f, 1.0f);
		auto slotF = [&](const int index) -> float& {
			return reinterpret_cast<float&>(thread->CurrentLocalSlot(index));
		};
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto setParamFloat = [&](Node* n, const int off, const float value) {
			if (n && n->m_Parameters)
				*reinterpret_cast<float*>(&n->m_Parameters[off / sizeof(uint32_t)]) = value;
		};
		auto popTail = [&]() {
			for (int i = 0; i < 0x19; ++i)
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
		auto sleepTail = [&](const int nextState) {
			thread->SetCurrentStackState(nextState);
			thread->SetSleepTime(-1.0f, false);
		};
		auto frameWaitTail = [&]() {
			thread->SetFrameWait((thread->IsSceneTimeSynced() ? Scene::TotalFrames : Scene::NewFrameNumber) + 1);
		};
		Node* const physic = ParamNode(node, 0x68);
		if (state < 0 || state > 0x1c)
		{
			popTail();
			return;
		}
		switch (state)
		{
		case 1:
		case 2: goto Gate2;
		case 3:
		case 4: goto Gate4;
		case 5:
		case 6: goto Gate6;
		case 7:
		case 8: goto Gate8;
		case 9:
		case 10: goto Gate10;
		case 0xb: goto Gate11;
		case 0xc: goto Gate12Entry;
		case 0xd: goto Gate13Entry;
		case 0xe: goto Gate14Entry;
		case 0xf: goto Gate15Entry;
		case 0x10: goto Gate16Entry;
		case 0x11: goto Gate17Entry;
		case 0x12: goto Gate18Entry;
		case 0x13: goto Gate19Entry;
		case 0x14: goto Gate20Entry;
		case 0x15: goto Gate21Entry;
		case 0x16: goto Gate22Entry;
		case 0x17:
		case 0x18: goto Gate24Entry;
		case 0x19:
		case 0x1a: goto Gate26Entry;
		case 0x1b:
		case 0x1c: goto Gate28Entry;
		case 0: break;
		}
		// State 0 body.
		thread->AdjustStackSize(0x19);
		thread->CurrentLocalSlot(7) = 0;
		thread->CurrentLocalSlot(8) = 0;
		thread->CurrentLocalSlot(9) = 0;
		slotF(10) = 1.0f;
		vec = Vector4f(0.0f, 0.0f, 0.0f, 1.0f);
		thread->CurrentLocalSlot(12) = 0;
		thread->CurrentLocalSlot(13) = 0;
		thread->CurrentLocalSlot(14) = 0;
		slotF(15) = 1.0f;
		if (ParamWord(node, 0x68) == 0)
		{
			sleepTail(1);
			return;
		}
		goto Lab3EED;
	Gate2:
		if (!gate(2))
			return;
	Lab3EED:
		if (ParamWord(node, 0x48) == 0)
		{
			sleepTail(3);
			return;
		}
	Lab3F36:
		if (ParamWord(node, 0x7c) == 0)
		{
			sleepTail(5);
			return;
		}
	Lab3F7F:
		thread->SetCurrentStackState(7);
		frameWaitTail();
		return;
	Gate4:
		if (!gate(4))
			return;
		goto Lab3F36;
	Gate6:
		if (!gate(6))
			return;
		goto Lab3F7F;
	Gate8:
		if (!gate(8))
			return;
		thread->SetCurrentStackState(9);
		frameWaitTail();
		return;
	Gate10:
		if (!gate(10))
			return;
		if (ParamWord(node, 0x68) != 0)
		{
			SendScript(physic, -20, nullptr);
			goto Gate11;
		}
		goto Lab4048;
	Gate11:
		if (!gate(0xb))
			return;
	Lab4048:
		if (node)
			node->_86B4B0(0x37);
		setParamFloat(node, 0x108, 10.0f);
		slotF(20) = 0.0f;
		thread->CurrentLocalSlot(21) = (ParamWord(node, 0x14) == 7) ? 10 : 5;
		goto CommonTail;
	Gate26Entry:
		if (!gate(0x1a))
			return;
		if (node)
			node->_86B4B0(0x3a);
		SetParamWord(node, 0x114, 1);
		goto CommonTail;
	Gate28Entry:
		if (!gate(0x1c))
			return;
		goto CommonTail;
	CommonTail:
		thread->CurrentLocalSlot(22) = 0;
		if (physic && paramFloat(physic, 0x294) == 0.0f)
		{
			//  Native @0x5C4128/@0x5C419C/@0x5C4218: all three
			//  calls use the params[0x7C] (GamePivot) node.
			Node* const gamePivot = ParamNode(node, 0x7c);
			if (gamePivot)
			{
				gamePivot->GetPos(vec);
				if (vec.y == 0.0f)
				{
					Vector4f vec2(0.0f, 0.0f, 0.0f, 0.0f);
					gamePivot->GetPos(vec2);
					vec = Vector4f(vec2.x, paramFloat(node, 0x10c) + 1.07f, vec2.z, 0.0f);
					gamePivot->SetPos(vec);
				}
			}
		}
		if (node)
			node->_86B4B0(0x2f);
		setParamFloat(node, 0xd4, 1.0f / paramFloat(physic, 0x84));
		if (node)
			node->_86B4B0(0x32);
		SetParamWord(node, 0xe0, 0);
		if (ParamWord(node, 0xd0) == 0)
		{
			uint32_t token = ParamWord(physic, 0x144);
			if (node)
				node->_86B4B0(0x37);
			if (token == 0)
				setParamFloat(node, 0x108, paramFloat(node, 0x108) - 1.0f);
			else
				setParamFloat(node, 0x108, 10.0f);
			{
				float v = paramFloat(node, 0x108);
				if (v < 0.0f)
					v = 0.0f;
				else if (v > 10.0f)
					v = 10.0f;
				if (node)
					node->_86B4B0(0x37);
				setParamFloat(node, 0x108, v);
			}
			token = ParamWord(physic, 0x144);
			uint32_t poll4 = 0;
			PollEntityProp_869E80(ParamNode(node, 0x58), 4, poll4);
			const bool isPlayer = node == (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84);
			if (token == 0 || poll4 == 0 || !isPlayer)
			{
				if (node)
					node->_86B4B0(0x35);
				SetParamWord(node, 0x100, 1);
				if (ParamWord(node, 0x14) == 8)
				{
					if (node)
						node->_86B4B0(0x35);
					SetParamWord(node, 0x100, 0);
				}
				if (isPlayer && ParamWord(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x30), 0xd4) == 1)
				{
					Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
					if (tBuiltin)
						tBuiltin->GetZeroVector(zeroVec);
					//  Native @0x5C447B: marker 0x0B on params[0x48];
					//  @0x5C44AB marker 0x0C on params[0x48];
					//  @0x5C44CF marker 0 on params[0x68].
					if (Node* const moveCtrl = ParamNode(node, 0x48))
					{
						moveCtrl->_86B4B0(0xb);
						SetParamWord(moveCtrl, 0x44, *reinterpret_cast<const uint32_t*>(&zeroVec.x));
						SetParamWord(moveCtrl, 0x48, *reinterpret_cast<const uint32_t*>(&zeroVec.y));
						SetParamWord(moveCtrl, 0x4c, *reinterpret_cast<const uint32_t*>(&zeroVec.z));
						moveCtrl->_86B4B0(0xc);
						SetParamWord(moveCtrl, 0x50, 0);
					}
					if (physic)
						physic->_86B4B0(0);
					SetParamWord(physic, 0x24, 0);
				}
				if ((int32_t)ParamWord(node, 0x120) < thread->CurrentLocalSlot(21) &&
				    (int32_t)ParamWord(physic, 0x294) == 0)
				{
					float vel[4] = {};
					if (Node* const moveCtrl = ParamNode(node, 0x48))
						static_cast<AnimLayer*>(moveCtrl)->GetVelocity(reinterpret_cast<uint32_t*>(vel));
					Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
					if (tBuiltin)
						tBuiltin->GetZeroVector(zeroVec);
					const float* zf = reinterpret_cast<const float*>(&zeroVec);
					const bool velZero = (vel[0] == zf[0] && vel[1] == zf[1] && vel[2] == zf[2]);
					uint32_t flagA = (velZero || paramFloat(physic, 0x328) > 15.0f) ? 1 : 0;
					uint32_t flagB = (paramFloat(physic, 0x24) == 0.0f || !isPlayer) ? 1 : 0;
					const float physPosX = paramFloat(physic, 0x108);
					const float physPosY = paramFloat(physic, 0x10c);
					const float physPosZ = paramFloat(physic, 0x110);
					const bool posEqZero = (physPosX == zf[0] && physPosY == zf[1] && physPosZ == zf[2]);
					if (!posEqZero || flagA == 0 || flagB == 0 || paramFloat(node, 0x108) > 0.0f)
					{
						if (node)
							node->_86B4B0(0x36);
						SetParamWord(node, 0x104, 1);
					}
					else if (ParamWord(node, 0x104) == 0)
					{
						if (node)
							node->_86B4B0(0x3d);
						SetParamWord(node, 0x120, ParamWord(node, 0x120) + 1);
						if (node)
							node->_86B4B0(0x35);
						SetParamWord(node, 0x100, 0);
						if (node)
							node->_86B4B0(0x24);
						SetParamWord(node, 0xa0, 0);
						const uint32_t parentWord = node->m_Parent ? (uint32_t)(uintptr_t)node->m_Parent : 0;
						const bool hasCtrl = !(ParamWord(ParamNode(node, 0x48), 0xa8) == 0 && ParamWord(ParamNode(node, 0x48), 0xa4) == 0);
						if (parentWord != ParamWord(CommonScriptNode, 0x84) && hasCtrl)
						{
							SendScript(physic, -19, nullptr);
							if (!gate(0xd))
								return;
							thread->CurrentLocalSlot(22) = 1;
						}
					//  State 13 resumes here (@0x5C47FF slot22=1
					//  then @0x5C4806 the phys[0x28] test).
				Physics28Check:
						if (ParamWord(physic, 0x28) != 0)
						{
							SendScript(physic, -21, nullptr);
							if (!gate(0xe))
								return;
							thread->CurrentLocalSlot(22) = 1;
						}
					VelocityHelperCall:
						ScriptThread::CurrentScriptNode = node;
						Helper_5C1590(thread, 0);
						if (!gate(0xf))
							return;
					}
					else
					{
						if (node)
							node->_86B4B0(0x36);
						SetParamWord(node, 0x104, 0);
					}
				}
			AfterVelocityChain:
				if (ParamWord(node, 0x100) != 0)
				{
					thread->CurrentLocalSlot(22) = 1;
					if (ParamWord(node, 0xa0) == 0)
					{
						if (node)
							node->_86B4B0(0x24);
						SetParamWord(node, 0xa0, 1);
						if (Node* const target = ParamNode(physic, 0x1f0))
							target->_86A250(0x44, nullptr);
						if (!gate(0x10))
							return;
					}
				AfterGate16:
					if (node)
						node->_86B4B0(0x3d);
					SetParamWord(node, 0x120, 0);
					ScriptThread::CurrentScriptNode = node;
					Helper_5C1C90(thread, 0);
					if (!gate(0x11))
						return;
				}
			}
			else
			{
				if (node)
					node->_86B4B0(0x24);
				SetParamWord(node, 0xa0, 1);
				uint32_t poll4b = 0;
				PollEntityProp_869E80(ParamNode(node, 0x58), 4, poll4b);
				uint32_t pollF5 = 0;
				if (Node* const p4Node = (Node*)(uintptr_t)poll4b)
					if (IsRegisteredNode(p4Node) && p4Node->m_ScriptEntity)
						p4Node->GetScriptEntityPropertyValue(0xf5, (uint8_t*)&pollF5);
				if (Node* const pf5Node = (Node*)(uintptr_t)pollF5)
					if (IsRegisteredNode(pf5Node))
						pf5Node->TriggerGlobalScript(0x1e6, nullptr);
				if (!gate(0xc))
					return;
				thread->CurrentLocalSlot(22) = 1;
			}
		}
	AfterFadeLoop:
		if (paramFloat(node, 0x44) != 0.0f)
		{
			if (node)
				node->_86B4B0(0x26);
			if (EntityListCount(ParamWord(node, 0xa8)) > 0)
			{
				thread->CurrentLocalSlot(22) = 1;
				if (node)
					node->_86B4B0(0x26);
				uint32_t poll28 = 0;
				{
					//  Native @0x5C49AC polls params[0x28] on
					//  element 0 of the params[0xA8] list.
					Node* const firstElem = (Node*)(uintptr_t)EntityListIndexWord(ParamWord(node, 0xa8), 0);
					if (firstElem && IsRegisteredNode(firstElem) && firstElem->m_ScriptEntity)
						firstElem->GetScriptEntityPropertyValue(0x28, (uint8_t*)&poll28);
				}
				float f28;
				std::memcpy(&f28, &poll28, sizeof(f28));
				float slot23 = paramFloat(node, 0x44) * Scene::TimePassed + f28;
				slotF(23) = slot23;
				if (slot23 < 0.0f || slot23 > 1.0f)
				{
					slotF(23) = (slot23 < 0.0f) ? 0.0f : 1.0f;
					if (node)
						node->_86B4B0(0xd);
					SetParamWord(node, 0x44, 0);
				}
				thread->CurrentLocalSlot(24) = 0;
				if (node)
					node->_86B4B0(0x26);
				if (thread->CurrentLocalSlot(24) <= EntityListCount(ParamWord(node, 0xa8)) - 1)
				{
					do
					{
						if (node)
							node->_86B4B0(0x26);
						bool hasFc = false;
						//  Native @0x5C4A49/@0x5C4ABF: HasPropertyId
						//  and setter 0x28 use the params[0xA8]
						//  element at slot24, not this node.
						Node* const elem = (Node*)(uintptr_t)EntityListIndexWord(ParamWord(node, 0xa8), thread->CurrentLocalSlot(24));
						{
							int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0xfc) };
							if (elem && elem->m_ScriptEntity)
							{
								//  Native HasProperty (0x86A0E0 by
								//  name) is modelled via the repo
								//  HasPropertyId form used by the
								//  other script ports for the
								//  Cache[0xFC] property word.
								elem->HasPropertyId(ga);
								hasFc = ga[0] != 0;
							}
						}
						if (hasFc)
						{
							if (node)
								node->_86B4B0(0x26);
							const float v = slotF(23);
							elem->CallPropertySetter(0x28, &v);
						}
						++thread->CurrentLocalSlot(24);
						if (node)
							node->_86B4B0(0x26);
					} while (thread->CurrentLocalSlot(24) <= EntityListCount(ParamWord(node, 0xa8)) - 1);
				}
				if (paramFloat(node, 0x44) == 0.0f)
				{
					float zero = 0.0f;
					node->TriggerGlobalScript(0x167, &zero);
					if (!gate(0x12))
						return;
				}
			}
		}
	AfterGate18Loop:
		slotF(20) += Scene::TimePassed;
		if (ParamWord(node, 0x14) == 7 || slotF(20) > 1.0f)
		{
			Orientation q;
			node->GetOrient(q);
			const float inv = 1.0f / std::sqrt(q.w * q.w + q.x * q.x + q.y * q.y + q.z * q.z);
			q.w *= inv;
			q.x *= inv;
			q.y *= inv;
			q.z *= inv;
			node->SetOrient(q);
			slotF(20) = 0.0f;
		}
		if (ParamWord(node, 0x14) == 7)
		{
			if (thread->CurrentLocalSlot(22) == 0)
			{
				SendScript(physic, -12, nullptr);
				if (!gate(0x15))
					return;
			}
		}
		else if (thread->CurrentLocalSlot(22) == 0)
		{
			SendScript(physic, -12, nullptr);
			if (!gate(0x13))
				return;
		Gate19Body:
			ScriptThread::CurrentScriptNode = node;
			Helper_5C1590(thread, 0);
			if (!gate(0x14))
				return;
		Gate20Body:
			if (node)
				node->_86B4B0(0x3a);
			SetParamWord(node, 0x114, 0);
		}
	AfterGate21:
		if (ParamWord(node, 0x11c) != 0)
		{
			if (Node* const scene = SceneNode(node))
			{
				uint32_t buf[1] = { 1 };
				scene->TriggerScript(0x46, 0x4b, (const uint8_t*)buf);
			}
			if (!gate(0x16))
				return;
		}
	AfterGate22:
		if (ParamWord(node, 0x114) == 0)
		{
			if (ParamWord(node, 0x110) == ParamWord(node, 0x10c))
			{
				thread->SetCurrentStackState(0x17);
				thread->SetSleepTime(0.1f, false);
				return;
			}
			goto Lab40A8;
		}
		thread->SetCurrentStackState(0x1b);
		frameWaitTail();
		return;
	Gate12Entry:
		if (!gate(0xc))
			return;
		thread->CurrentLocalSlot(22) = 1;
		goto AfterFadeLoop;
	Gate13Entry:
		if (!gate(0xd))
			return;
		thread->CurrentLocalSlot(22) = 1;
		goto Physics28Check;
	Gate14Entry:
		if (!gate(0xe))
			return;
		thread->CurrentLocalSlot(22) = 1;
		goto VelocityHelperCall;
	Gate15Entry:
		if (!gate(0xf))
			return;
		goto AfterVelocityChain;
	Gate16Entry:
		if (!gate(0x10))
			return;
		goto AfterGate16;
	Gate17Entry:
		if (!gate(0x11))
			return;
		goto AfterFadeLoop;
	Gate18Entry:
		if (!gate(0x12))
			return;
		goto AfterGate18Loop;
	Gate19Entry:
		if (!gate(0x13))
			return;
		goto Gate19Body;
	Gate20Entry:
		if (!gate(0x14))
			return;
		goto Gate20Body;
	Gate21Entry:
		if (!gate(0x15))
			return;
		goto AfterGate21;
	Gate22Entry:
		if (!gate(0x16))
			return;
		goto AfterGate22;
	Gate24Entry:
		if (!gate(0x18))
			return;
		goto Lab40A8;
	Lab40A8:
		thread->SetCurrentStackState(0x19);
		frameWaitTail();
	}


	// Native 0x5C30E0 (method id 0x13C, thread Handler_5C3060),
	// 0x5C30E0-0x5C320F ret (objdump + REA pseudocode). Purpose:
	// clear stale pair/list params left by unloaded nodes:
	// pair block on params[0x24] (marker 5 on the node, helper
	// @0x629490 with CurrentScriptNode=Common, params[0x24] =
	// pair[0]); then, while no saved callstack, list blocks on
	// params[0xA8] (marker 0x26) and params[0xD8] (marker 0x30)
	// (helper @0x62F310 under Common, marker, Global[65]
	// ListType::Delete of the old list, params = filtered);
	// finally marker(10), params[0x38]=0. Decrease tail.
	// Sentry State_5C9160 shape (@0x629490/@0x62F310 ported).
	static void State_5C30E0(ScriptThread* t, void*)
	{
		Trace("[character_root] state 0x5C30E0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		auto clearWord = [&](const int byteOffset, const uint32_t marker) -> bool {
			uint32_t tmp[2] = { 0, ParamWord(node, byteOffset) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(t, tmp);
			if (node)
				node->_86B4B0(marker);
			SetParamWord(node, byteOffset, tmp[0]);
			return !t->HasSavedCallStack();
		};
		auto clearList = [&](const int byteOffset, const uint32_t marker) -> bool {
			uint32_t tmp[2] = { 0, ParamWord(node, byteOffset) };
			if (node)
				node->_86B4B0(marker);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::FilterListPairEraseTaggedForUnload(t, tmp);
			if (node)
				node->_86B4B0(marker);
			DataType* const listType = (DataType*)GlobalScriptsArray[65];
			if (listType && node && node->m_Parameters)
				listType->Delete((char*)&node->m_Parameters[byteOffset / 4]);
			SetParamWord(node, byteOffset, tmp[0]);
			return !t->HasSavedCallStack();
		};
		if (!clearWord(0x24, 0x5))
			goto tail;
		if (!clearList(0xa8, 0x26))
			goto tail;
		if (!clearList(0xd8, 0x30))
			goto tail;
		if (node)
			node->_86B4B0(10);
		SetParamWord(node, 0x38, 0);
	tail:
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C3210 (method id 0x1E7, thread Handler_5C3060),
	// 0x5C3210-0x5C329D ret (objdump). Purpose: resolve the
	// "Draw" child by name when the args string equals "ai"
	// (tSTRING PerformOperation(1) equality @0x48?? via
	// tSTRING [0xA3CEB0] vtable+0x44 with buf {out,"ai",*args};
	// modelled as a string compare, repo StringType
	// PerformOperation being a no-op): FindNode_Impl(node,
	// "Draw") -> local0; when no saved callstack and found,
	// TriggerGlobalScript(0x532, nullptr) on the found node.
	// Decrease tail.
	static void State_5C3210(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C3210\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		const char* const argStr = (const char*)(uintptr_t)ArgWord(args);
		const bool isAi = argStr && std::strcmp(argStr, "ai") == 0;
		if (isAi)
		{
			int fa[2] = { 0, (int)(uintptr_t)"Draw" };
			if (node)
				node->FindNode_Impl(fa);
			t->CurrentLocalSlot(0) = fa[0];
			if (!t->HasSavedCallStack() && fa[0] != 0)
			{
				if (Node* const found = (Node*)(uintptr_t)(uint32_t)fa[0])
					if (IsRegisteredNode(found))
						found->TriggerGlobalScript(0x532, nullptr);
			}
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C32A0 (method id 0x1D7, thread Handler_5C3060),
	// 0x5C32A0-0x5C32D7 ret (objdump). Purpose: when the
	// current node is the player node (Common params[0x84]
	// word), fire TriggerGlobalScript(0x2C7, {1}) on it.
	// Decrease tail either way.
	static void State_5C32A0(ScriptThread* t, void*)
	{
		Trace("[character_root] state 0x5C32A0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && (uint32_t)(uintptr_t)node == ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t buf[1] = { 1 };
			node->TriggerGlobalScript(0x2c7, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C3610 (method id 0x2C7, thread Handler_5C3060),
	// 0x5C3610-0x5C3631 (tail jmp), int3 pad to 0x5C3640
	// (objdump). Purpose: set bone control on the character
	// at params[0x50] from (*args != 0) via
	// Character::SetIsBoneControl (@0x50B410). Decrease tail.
	static void State_5C3610(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C3610\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (Node* const boneNode = ParamNode(node, 0x50))
			static_cast<Character*>(boneNode)->SetIsBoneControl(ArgWord(args) != 0);
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C1C20-0x5C1C82 ret (helper called from
	// State_5C3640 with (thread, &out); objdump). Purpose:
	// report whether the character is in a bone-control
	// stance: params[0x14] != 7 -> *out = 0; else send -8
	// (&local) to the params[0x8C] node and *out = 1 when the
	// send arg word is nonzero and that node's params[0x20]
	// word is 3, 4 or 9.
	static void Helper_5C1C20(ScriptThread*, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (out)
			*out = 0;
		if (!out || !node || !node->m_Parameters)
			return;
		if (ParamWord(node, 0x14) != 7)
			return;
		uint32_t local = 0;
		SendScript(ParamNode(node, 0x8c), -8, &local);
		const uint32_t word20 = ParamWord(ParamNode(node, 0x8c), 0x20);
		if (local != 0 && (word20 == 3 || word20 == 4 || word20 == 9))
			*out = 1;
	}

	// Native 0x5C3640 (method id 0x42F, thread Handler_5C3060),
	// 0x5C3640-0x5C3667 (tail jmp) (objdump). Purpose: write
	// the negation of Helper_5C1C20's stance flag into
	// *args (dword). Decrease tail.
	static void State_5C3640(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C3640\n");
		uint32_t out = 0;
		Helper_5C1C20(t, &out);
		if (args)
			*reinterpret_cast<uint32_t*>(args) = (out == 0) ? 1 : 0;
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C4EE0 (method id 0x32F, thread Handler_5C3DB0),
	// 0x5C4EE0-0x5C4EF6 (tail jmp) (objdump). Purpose: zero
	// local slot0 of the current frame. Decrease tail.
	static void State_5C4EE0(ScriptThread* t, void*)
	{
		Trace("[character_root] state 0x5C4EE0\n");
		t->CurrentLocalSlot(0) = 0;
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C4F00 (method id 0x30D, thread Handler_5C3DB0),
	// 0x5C4F00-0x5C4F16 (tail jmp) (objdump). Purpose: clear
	// the Sleeping flag bit and frame-wait deadline -1
	// ([thread+0x34] &= 0xFEFFFFFF, [thread+0x30] = -1).
	// Decrease tail.
	static void State_5C4F00(ScriptThread* t, void*)
	{
		Trace("[character_root] state 0x5C4F00\n");
		t->ClearSleepingAndFrameWait();
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C4F20 (method id 0x278, thread Handler_5C3DB0),
	// 0x5C4F20-0x5C4F37 (tail jmp) (objdump). Purpose: set
	// local slot1 of the current frame to 2. Decrease tail.
	static void State_5C4F20(ScriptThread* t, void*)
	{
		Trace("[character_root] state 0x5C4F20\n");
		t->CurrentLocalSlot(1) = 2;
		t->DecreaseStateMessageCount();
	}

	// Shared body of State_5C7B90 (0x324) / State_5C7C00
	// (0x2E7) (identical native bodies, REA pseudocode +
	// objdump shape). Purpose: marker(0x26) on the node,
	// index-of *args in the params[0xA8] entity list
	// (Global[65] PerformOperation(7)) -> local slot19 of the
	// current frame (byte offset +0x4C from the locals base).
	// Decrease tail.
	static void EntityIndexState_A8(ScriptThread* t, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x26);
		t->CurrentLocalSlot(19) = EntityListIndexOf(ParamWord(node, 0xa8), ArgWord(args));
		t->DecreaseStateMessageCount();
	}
	static void State_5C7B90(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C7B90\n");
		EntityIndexState_A8(t, args);
	}
	static void State_5C7C00(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C7C00\n");
		EntityIndexState_A8(t, args);
	}

	// Native 0x5C7C70 (method id 0x31F, thread Handler_5C3DB0),
	// 0x5C7C70-0x5C7D27 ret (objdump). Purpose: drive the
	// fade rate at params[0x44] from the args float: <= 0 ->
	// SetOpacity(1.0f) (@0x4A5BA0) on params[0x50] node,
	// marker(0xD), params[0x44] = 0.0f; > 0 ->
	// TriggerGlobalScript(0x167, {1}) on this node (saved
	// callstack bails to the Decrease tail, skipping the
	// store), SetOpacity(0.0f), marker(0xD), params[0x44] =
	// 1.0f / *args. When params[0x114] was 0: marker(0x3A),
	// params[0x114]=1, clear Sleeping + deadline -1. The
	// params[0x44] store precedes the params[0x114] test.
	static void State_5C7C70(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C7C70\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		float rate = 0.0f;
		const float argF = args ? *reinterpret_cast<const float*>(args) : 0.0f;
		auto setOpacity = [&](const float value) {
			if (Node* const target = ParamNode(node, 0x50))
				static_cast<Character*>(target)->SetOpacity(value);
		};
		if (!(argF > 0.0f))
		{
			setOpacity(1.0f);
			if (node)
				node->_86B4B0(0xd);
			rate = 0.0f;
		}
		else
		{
			uint32_t buf[1] = { 1 };
			if (node)
				node->TriggerGlobalScript(0x167, buf);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			setOpacity(0.0f);
			if (node)
				node->_86B4B0(0xd);
			rate = 1.0f / argF;
		}
		if (node && node->m_Parameters)
			*reinterpret_cast<float*>(&node->m_Parameters[0x44 / sizeof(uint32_t)]) = rate;
		if (ParamWord(node, 0x114) == 0)
		{
			if (node)
				node->_86B4B0(0x3a);
			SetParamWord(node, 0x114, 1);
			t->ClearSleepingAndFrameWait();
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C7D30 (method id 0x339, thread Handler_5C3DB0):
	// mirror of State_5C7C70 with inverted opacity/rate
	// (objdump): args float <= 0 -> SetOpacity(0.0f) on
	// params[0x50] node, marker(0xD), params[0x44] = 0.0f;
	// > 0 -> TriggerGlobalScript(0x167,{1}) on this node
	// (saved bail skips the store), SetOpacity(1.0f),
	// marker(0xD), params[0x44] = -(1.0f / *args). Then the
	// params[0x114] wake tail as in State_5C7C70. Decrease.
	static void State_5C7D30(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C7D30\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		float rate = 0.0f;
		const float argF = args ? *reinterpret_cast<const float*>(args) : 0.0f;
		auto setOpacity = [&](const float value) {
			if (Node* const target = ParamNode(node, 0x50))
				static_cast<Character*>(target)->SetOpacity(value);
		};
		if (!(argF > 0.0f))
		{
			setOpacity(0.0f);
			if (node)
				node->_86B4B0(0xd);
			rate = 0.0f;
		}
		else
		{
			uint32_t buf[1] = { 1 };
			if (node)
				node->TriggerGlobalScript(0x167, buf);
			if (t->HasSavedCallStack())
			{
				t->DecreaseStateMessageCount();
				return;
			}
			setOpacity(1.0f);
			if (node)
				node->_86B4B0(0xd);
			rate = -(1.0f / argF);
		}
		if (node && node->m_Parameters)
			*reinterpret_cast<float*>(&node->m_Parameters[0x44 / sizeof(uint32_t)]) = rate;
		if (ParamWord(node, 0x114) == 0)
		{
			if (node)
				node->_86B4B0(0x3a);
			SetParamWord(node, 0x114, 1);
			t->ClearSleepingAndFrameWait();
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C84F0 (method id 0x161, thread Handler_5C3060),
	// 0x5C84F0-0x5C87AD ret (REA pseudocode + objdump).
	// Purpose: reset the character's sub-controllers, then
	// install the per-frame Handler_5C3DB0. For each nonzero
	// params word in order (each send followed by the saved
	// bail to the Decrease tail): params[0x48] node gets -6;
	// params[0x4C]/[0x5C]/[0x28] nodes get -2; params[0x54]
	// node TriggerGlobalScript(0x11E); params[0x64] node -5;
	// params[0x68] node -2; params[0x6C] node -7;
	// params[0x70] node -3; params[0x88]/[0x8C] nodes -2;
	// params[0x74] node -3; params[0x58] node Trigger 0x11E.
	// Then marker(0x2A), params[0xB8]=0; marker(0x29),
	// params[0xB4]=0; GetPos (@0x483620); marker(0x2B),
	// params[0xBC..0xC4] = pos xyz. When this node is the
	// Common84 player node: TriggerGlobalScript(0x2C7,{1})
	// on it, send -4 {Common84 word} to Cache params[0x27C]
	// node, send -6 {Common84 word} to Cache params[0x26C]
	// node (saved bail after each). Finally
	// StoreMethodInformation via 0x48CE10 (phase 0):
	// (Handler_5C3060, 0, Handler_5C3DB0, node,
	// GlobalScriptsArray[278] [0xA3BBFC]); Decrease tail.
	static void State_5C84F0(ScriptThread* t, void*)
	{
		Trace("[character_root] state 0x5C84F0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		auto cascadeSend = [&](const int off, const int scriptId) -> bool {
			if (ParamWord(node, off) == 0)
				return true;
			SendScript(ParamNode(node, off), scriptId, nullptr);
			//  Port shim: the dispatcher leaves a synthetic ref behind after a
			//  nested send that scheduled no continuation frame, whereas the
			//  native 0x869E60 send leaves [thread+0x3C] clear. Consume it so
			//  the linear cascade below (0xB4/0xB8 reset, GetPos -> 0xBC..0xC4
			//  stamp, Handler_5C3DB0 install) runs as in native instead of
			//  bailing to the Decrease tail after the first send.
			t->ConsumeSyntheticCallRef();
			return !t->HasSavedCallStack();
		};
		auto cascadeTrigger = [&](const int off) -> bool {
			if (ParamWord(node, off) == 0)
				return true;
			if (Node* const target = ParamNode(node, off))
				target->TriggerGlobalScript(0x11e, nullptr);
			//  Port shim (same as cascadeSend above): a completed nested
			//  trigger with no continuation frame leaves a synthetic ref
			//  in the port, whereas native leaves [thread+0x3C] clear.
			//  Consume it so the cascade continues as in native; a real
			//  continuation ref is untouched and still bails.
			t->ConsumeSyntheticCallRef();
			return !t->HasSavedCallStack();
		};
		if (!cascadeSend(0x48, -6)) goto tail;
		if (!cascadeSend(0x4c, -2)) goto tail;
		if (!cascadeSend(0x5c, -2)) goto tail;
		if (!cascadeSend(0x28, -2)) goto tail;
		if (!cascadeTrigger(0x54)) goto tail;
		if (!cascadeSend(0x64, -5)) goto tail;
		if (!cascadeSend(0x68, -2)) goto tail;
		if (!cascadeSend(0x6c, -7)) goto tail;
		if (!cascadeSend(0x70, -3)) goto tail;
		if (!cascadeSend(0x88, -2)) goto tail;
		if (!cascadeSend(0x8c, -2)) goto tail;
		if (!cascadeSend(0x74, -3)) goto tail;
		if (!cascadeTrigger(0x58)) goto tail;
		node->_86B4B0(0x2a);
		SetParamWord(node, 0xb8, 0);
		node->_86B4B0(0x29);
		SetParamWord(node, 0xb4, 0);
		{
			Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
			node->GetPos(pos);
			node->_86B4B0(0x2b);
			if (node->m_Parameters)
			{
				node->m_Parameters[0xbc / sizeof(uint32_t)] = *reinterpret_cast<const uint32_t*>(&pos.x);
				node->m_Parameters[0xc0 / sizeof(uint32_t)] = *reinterpret_cast<const uint32_t*>(&pos.y);
				node->m_Parameters[0xc4 / sizeof(uint32_t)] = *reinterpret_cast<const uint32_t*>(&pos.z);
			}
		}
		if (node == (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84))
		{
			//  Port shim (see cascadeSend above): each of these three nested
			//  dispatches can leave a synthetic ref for a send that already
			//  ran. Native 0x5C84F0 tests the raw [thread+0x3C] word, which
			//  stays clear when the callee scheduled no continuation, so the
			//  install below still runs. Consume first, then test.
			auto continueIfNotScheduled = [&]() -> bool {
				t->ConsumeSyntheticCallRef();
				return !t->HasSavedCallStack();
			};
			uint32_t buf[1] = { 1 };
			node->TriggerGlobalScript(0x2c7, buf);
			if (!continueIfNotScheduled())
				goto tail;
			uint32_t wordBuf[1] = { ParamWord(CommonScriptNode, 0x84) };
			SendScript(ParamNode(CacheScriptNode, 0x27c), -4, wordBuf);
			if (!continueIfNotScheduled())
				goto tail;
			SendScript(ParamNode(CacheScriptNode, 0x26c), -6, wordBuf);
			if (!continueIfNotScheduled())
				goto tail;
		}
		t->StoreMethodInformation(&Handler_5C3060, 0, &Handler_5C3DB0,
		                          node,
		                          (Scriptbaked*)GlobalScriptsArray[278]);
	tail:
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C4F40 (method id 0xD7, thread Handler_5C3DB0),
	// 0x5C4F40-0x5C5398 ret (REA pseudocode + objdump receiver
	// tracking). Purpose: apply a spawn/transform packet
	// (args words: w0 float scale, w1/w2 entity node words,
	// w3 float, w4..w6 vec3, w7..w9 vec3, w10 float) to the
	// params[0x58] node. Bail to the Decrease tail when
	// params[0x58] == 0; poll prop 0xA7A on it -- on -1 fire
	// TriggerGlobalScript(0x11E) on it (saved bail). Then
	// marker(0x3A), params[0x114]=1. Scale: HasPropertyId(
	// Cache params[0xCC]) on the w2 node; absent -> w0.
	// Present -> marker(0xFB) on Cache, poll prop 0 on w2
	// (index1), elem = Cache params[0x46C] list[index1];
	// elem==0 -> w0; else marker(0xFB) on Cache, poll prop 0
	// on w2 again (discarded), poll prop 0 on elem (float)
	// -> scale = w0 * that. CallPropertySetter(0x64A, scale)
	// on params[0x58] node. When w1 != 0: HasPropertyId(
	// Cache[0xAC]) on w1 node; then poll 0x372 on it
	// (discarded); HasPropertyId(Cache[0x1C8]); then
	// poll64A * poll2A4 (both modelled on the params[0x58]
	// node; the 0x2A4 receiver slot is stack-tracked in
	// native and the params58 node fits every other poll
	// here) -> setter64A. Then setter64B(w1), setter64C(w2),
	// setter64D(w3 float); marker(0xF6); poll 0x191 on the
	// Cache46C elem at index1 (0 when the scale branch was
	// not taken) -> inv = 1/poll; setter64E({w4,w5,w6}*inv
	// as vec4 with 4th word = x, the native stack reuse) and
	// setter64F({w7,w8,w9,x}); Helper_5C1C20 stance flag ->
	// setter650(flag==0 ? w10 : 0.0f); TriggerGlobalScript
	// (0x534) on params[0x58] node; when no saved stack,
	// params[0x14] != 7 and poll100 on it == 0 ->
	// TriggerGlobalScript(0x609). Decrease tail.
	static void State_5C4F40(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C4F40\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters || ParamWord(node, 0x58) == 0)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		Node* const target = ParamNode(node, 0x58);
		auto pollTarget = [&](const uint32_t propId, uint32_t& out) {
			out = 0;
			if (target && target->m_ScriptEntity)
				target->GetScriptEntityPropertyValue((const int)propId, (uint8_t*)&out);
		};
		{
			uint32_t pollWord = 0;
			pollTarget(0xa7a, pollWord);
			if ((int32_t)pollWord == -1)
			{
				if (target)
					target->TriggerGlobalScript(0x11e, nullptr);
				if (t->HasSavedCallStack())
				{
					t->DecreaseStateMessageCount();
					return;
				}
			}
		}
		node->_86B4B0(0x3a);
		SetParamWord(node, 0x114, 1);
		const uint32_t* const w = args ? reinterpret_cast<const uint32_t*>(args) : nullptr;
		auto wordAt = [&](const int i) -> uint32_t { return w ? w[i] : 0; };
		auto floatAt = [&](const int i) -> float {
			const uint32_t bits = wordAt(i);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		Node* const arg1Node = (Node*)(uintptr_t)wordAt(1);
		Node* const arg2Node = (Node*)(uintptr_t)wordAt(2);
		auto hasPropId = [&](Node* n, const uint32_t propWord) -> bool {
			int ga[2] = { 0, (int)propWord };
			if (n && IsRegisteredNode(n) && n->m_ScriptEntity)
				n->HasPropertyId(ga);
			return ga[0] != 0;
		};
		uint32_t pollIndex = 0;
		float scale = floatAt(0);
		if (hasPropId(arg2Node, ParamWord(CacheScriptNode, 0xcc)))
		{
			const uint32_t listWord = ParamWord(CacheScriptNode, 0x46c);
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xfb);
			PollEntityProp_869E80(arg2Node, 0, pollIndex);
			uint32_t elemWord = 0;
			{
				DataType* const listType = (DataType*)GlobalScriptsArray[65];
				if (listType && listWord)
				{
					uint32_t word = listWord;
					uint32_t out = 0;
					int idx = (int)pollIndex;
					int* pp[3] = { (int*)&out, &idx, (int*)&word };
					listType->PerformOperation(10, pp);
					elemWord = out;
				}
			}
			if (elemWord != 0)
			{
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xfb);
				uint32_t discarded = 0;
				PollEntityProp_869E80(arg2Node, 0, discarded);
				uint32_t elemPoll = 0;
				PollEntityProp_869E80((Node*)(uintptr_t)elemWord, 0, elemPoll);
				float elemFloat;
				std::memcpy(&elemFloat, &elemPoll, sizeof(elemFloat));
				scale = floatAt(0) * elemFloat;
			}
		}
		if (target)
			target->CallPropertySetter(0x64a, &scale);
		if (wordAt(1) != 0)
		{
			if (hasPropId(arg1Node, ParamWord(CacheScriptNode, 0xac)))
			{
				//  Native @0x5C50D6: the second HasPropertyId
				//  receiver is the 0x372 poll result on args[1],
				//  and @0x5C513D polls 0x2A4 on the second 0x372
				//  poll result.
				uint32_t poll372 = 0;
				if (arg1Node && IsRegisteredNode(arg1Node) && arg1Node->m_ScriptEntity)
					arg1Node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&poll372);
				if (hasPropId((Node*)(uintptr_t)poll372, ParamWord(CacheScriptNode, 0x1c8)))
				{
					uint32_t poll64A = 0;
					pollTarget(0x64a, poll64A);
					uint32_t poll372b = 0;
					if (arg1Node && IsRegisteredNode(arg1Node) && arg1Node->m_ScriptEntity)
						arg1Node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&poll372b);
					uint32_t poll2A4 = 0;
					if (Node* const rcv2A4 = (Node*)(uintptr_t)poll372b)
						if (IsRegisteredNode(rcv2A4) && rcv2A4->m_ScriptEntity)
							rcv2A4->GetScriptEntityPropertyValue(0x2a4, (uint8_t*)&poll2A4);
					float f64A, f2A4;
					std::memcpy(&f64A, &poll64A, sizeof(f64A));
					std::memcpy(&f2A4, &poll2A4, sizeof(f2A4));
					const float combined = f64A * f2A4;
					if (target)
						target->CallPropertySetter(0x64a, &combined);
				}
			}
		}
		{
			const uint32_t v1 = wordAt(1);
			if (target)
				target->CallPropertySetter(0x64b, &v1);
			const uint32_t v2 = wordAt(2);
			if (target)
				target->CallPropertySetter(0x64c, &v2);
			const float v3 = floatAt(3);
			if (target)
				target->CallPropertySetter(0x64d, &v3);
		}
		//  Native @0x5C51CE: marker 0xF6 on the Cache node.
		if (CacheScriptNode)
			CacheScriptNode->_86B4B0(0xf6);
		float inv191 = 0.0f;
		{
			//  Native @0x5C51C8/@0x5C51EC: Cache params[0x458]
			//  element 1 (element stride = list(entity)
			//  m_ListElementSize), then poll 0x191 on it.
			Node* const elem191 = (Node*)(uintptr_t)EntityListIndexWord(ParamWord(CacheScriptNode, 0x458), 1);
			uint32_t poll191 = 0;
			if (elem191 && IsRegisteredNode(elem191) && elem191->m_ScriptEntity)
				elem191->GetScriptEntityPropertyValue(0x191, (uint8_t*)&poll191);
			float f191;
			std::memcpy(&f191, &poll191, sizeof(f191));
			inv191 = 1.0f / f191;
		}
		{
			const float vx = floatAt(4) * inv191;
			const float vy = floatAt(5) * inv191;
			const float vz = floatAt(6) * inv191;
			const float buf4[4] = { vx, vy, vz, vx };
			if (target)
				target->CallPropertySetter(0x64e, buf4);
			const float buf4b[4] = { floatAt(7), floatAt(8), floatAt(9), vx };
			if (target)
				target->CallPropertySetter(0x64f, buf4b);
		}
		ScriptThread::CurrentScriptNode = node;
		{
			uint32_t stance = 0;
			Helper_5C1C20(t, &stance);
			const float v650 = (stance == 0) ? floatAt(10) : 0.0f;
			if (target)
				target->CallPropertySetter(0x650, &v650);
		}
		if (target)
			target->TriggerGlobalScript(0x534, nullptr);
		if (!t->HasSavedCallStack() && ParamWord(node, 0x14) != 7)
		{
			uint32_t poll100 = 0;
			//  Native @0x5C537C polls prop 0x64 via 0x869E80
			//  (GetEntityPropertyValue), not 0x86A6A0.
			PollEntityProp_869E80(target, 100, poll100);
			if (poll100 == 0 && target)
				target->TriggerGlobalScript(0x609, nullptr);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C32E0 (method id 0x34A, thread Handler_5C3060),
	// 0x5C32E0-0x5C360F ret (REA pseudocode + objdump receiver
	// tracking). Purpose: sweep the params[0xD8] entity list:
	// slot1 (frame local1) = 0, marker(0x30); for each element
	// (marker(0x30) per test/body): poll prop 0x12 (0x869E80)
	// on the element; when 0: marker(0x30), poll prop 5; when
	// nonzero: marker(0x30), poll prop 0xF5 (0x86A6A0) ->
	// TriggerGlobalScript(0x2F1) on that result node; marker
	// (0x30), poll prop 5 again -> TriggerGlobalScript(0x2AB)
	// on it; marker(0x30), poll prop 5 a third time ->
	// Helper_62E140 under CommonScriptNode; marker(0x30),
	// send -10 {element word} to Cache254 params[0x40] node
	// (saved bail to the Decrease tail after each). Then
	// _86A250(0x46, {2}) on params[0x50] node; marker(0x30),
	// poll prop 7 on the element -> TriggerGlobalScript
	// (0x2E7, {poll}) on this node. Loop tail marker(0x30);
	// finally marker(0x30) + op3 clear of params[0xD8].
	// Decrease tail.
	static void State_5C32E0(ScriptThread* t, void*)
	{
		Trace("[character_root] state 0x5C32E0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		auto marker30 = [&]() { node->_86B4B0(0x30); };
		auto pollElem = [&](Node* elemNode, const uint32_t propId, uint32_t& out) {
			out = 0;
			if (elemNode && IsRegisteredNode(elemNode) && elemNode->m_ScriptEntity)
				elemNode->GetScriptEntityPropertyValue((const int)propId, (uint8_t*)&out);
		};
		auto triggerOnWord = [&](const uint32_t word, const int scriptId, void* buf) {
			if (Node* const target = (Node*)(uintptr_t)word)
				if (IsRegisteredNode(target))
					target->TriggerGlobalScript(scriptId, buf);
		};
		t->CurrentLocalSlot(1) = 0;
		marker30();
		if (t->CurrentLocalSlot(1) <= EntityListCount(ParamWord(node, 0xd8)) - 1)
		{
			do
			{
				marker30();
				const uint32_t elemWord = EntityListIndexWord(ParamWord(node, 0xd8), t->CurrentLocalSlot(1));
				Node* const elemNode = (Node*)(uintptr_t)elemWord;
				uint32_t pollWord = 0;
				PollEntityProp_869E80(elemNode, 0x12, pollWord);
				if (pollWord == 0)
				{
					marker30();
					PollEntityProp_869E80(elemNode, 5, pollWord);
					if (pollWord != 0)
					{
						marker30();
						uint32_t pollF5 = 0;
						pollElem(elemNode, 0xf5, pollF5);
						triggerOnWord(pollF5, 0x2f1, nullptr);
						if (t->HasSavedCallStack())
							goto tail;
						marker30();
						PollEntityProp_869E80(elemNode, 5, pollWord);
						triggerOnWord(pollWord, 0x2ab, nullptr);
						if (t->HasSavedCallStack())
							goto tail;
						marker30();
						PollEntityProp_869E80(elemNode, 5, pollWord);
						{
							int slot = (int)pollWord;
							ScriptThread::CurrentScriptNode = CommonScriptNode;
							Helper_62E140(t, &slot);
						}
						if (t->HasSavedCallStack())
							goto tail;
						ScriptThread::CurrentScriptNode = node;
						marker30();
						uint32_t sendBuf[1] = { elemWord };
						SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -10, sendBuf);
						if (t->HasSavedCallStack())
							goto tail;
					}
					{
						uint32_t buf[1] = { 2 };
						if (Node* const target = ParamNode(node, 0x50))
							target->_86A250(0x46, buf);
					}
					if (t->HasSavedCallStack())
						goto tail;
					marker30();
					uint32_t poll7 = 0;
					PollEntityProp_869E80(elemNode, 7, poll7);
					uint32_t buf[1] = { poll7 };
					node->TriggerGlobalScript(0x2e7, buf);
					if (t->HasSavedCallStack())
						goto tail;
				}
				++t->CurrentLocalSlot(1);
				marker30();
			} while (t->CurrentLocalSlot(1) <= EntityListCount(ParamWord(node, 0xd8)) - 1);
		}
		marker30();
		EntityListClear(ParamWord(node, 0xd8));
	tail:
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C7E50-0x5C84E8 ret (helper called from
	// State_5C88F0 / State_5C87B0 / State_5C8870 with
	// (thread, 0); REA pseudocode + objdump receiver
	// tracking). Purpose: reset the character's controllers
	// for a respawn/teleport. Sequence (saved-callstack bail
	// returns after every send/trigger/dispatch site):
	// marker(5), params[0x24]=0, marker(0x30); walk the
	// params[0xD8] entity list firing TriggerGlobalScript
	// (0x2E7, {elemWord}) on this node per element (marker
	// (0x30) after each); _86A250(0x46,{2}), (0x46,{0}),
	// (0x46,{1}) on params[0x50] node; marker(0x30), op3
	// clear of the params[0xD8] list (Global[65]); markers
	// 7/8/5/6 on params[0x6C] node zeroing its params
	// [0x28]/[0x2C]/[0x20]/[0x24]; send -5 then -3 (null) to
	// params[0x48] node, _86A250(0x49,null) on it;
	// marker(0x1C) on it + params[0xB8]=0, marker(0x1A) +
	// params[0xA8]=0, send -82 (null) to it; send -4 (null)
	// to params[0x4C] node; marker(5) on it + params[0x20]=1;
	// AnimLayer::SetIsFrozen(false) (@0x5010E0) on it;
	// send -7 (null) to params[0x64] node; marker(0xA) on
	// it + params[0x40]=0; send -9 (null) to params[0x6C]
	// node; TriggerGlobalScript(0x11F) on params[0x58] node;
	// AddScriptProperty(2,{0}) on params[0x54] node, poll+
	// set prop 0x8A5 on it, op3-clear the poll result list,
	// TriggerGlobalScript(0x93) on it; AddScriptProperty
	// (0x2B,{0}) on params[0x58] node, poll+set 0x11A9, op3
	// clear result, poll+set 0x8A5, op3 clear, poll+set
	// 0x8A1, op3 clear of that word, AddScriptProperty
	// (0x58,{0}) on params[0x58] node; marker(0x2A) +
	// params[0x68]node params[0x144]=0, marker(0x33) +
	// params[0x1AC]=0, marker(0x29) + params[0x140]=0;
	// send -14 {0} to params[0x68] node; marker(4) +
	// params[0x34]=0, marker(0x75) + params[0x328]=0 on it;
	// Cache params[0x2B4]==0 -> send -19 {zero-vector} else
	// send -20 {Cache2B4 word}, both to params[0x48] node;
	// SetPos(GetZeroVector) on this node; marker(0x38),
	// params[0x10C]=0; when params[0x24] != 0: marker(0xFC)
	// on Cache params[0x470] node, poll 0x2AF on
	// params[0x24] node; when Cache470 list elem0 != 0:
	// marker(0xFC) on Cache470 node again, poll 0x2AF ->
	// idx, poll 0xADA on list470[idx] node, marker(0x38),
	// params[0x10C] = pollADA word, marker(0x39),
	// params[0x110] = params[0x10C]; marker(0x1C) on this
	// node, params[0x28] node's params[0x78] = 0xFFFFD8F0.
	static void Helper_5C7E50(ScriptThread* t, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		auto bail = [&]() { return t->HasSavedCallStack(); };
		auto markerOn = [&](Node* n, const uint32_t mark) {
			if (n)
				n->_86B4B0(mark);
		};
		node->_86B4B0(5);
		SetParamWord(node, 0x24, 0);
		node->_86B4B0(0x30);
		for (int i = 0; i < EntityListCount(ParamWord(node, 0xd8)); ++i)
		{
			const uint32_t elemWord = EntityListIndexWord(ParamWord(node, 0xd8), i);
			uint32_t buf[1] = { elemWord };
			node->TriggerGlobalScript(0x2e7, buf);
			if (bail())
				return;
			node->_86B4B0(0x30);
		}
		{
			Node* const target = ParamNode(node, 0x50);
			const uint32_t vals[3] = { 2, 0, 1 };
			for (uint32_t v : vals)
			{
				uint32_t buf[1] = { v };
				if (target)
					target->_86A250(0x46, buf);
				if (bail())
					return;
			}
		}
		node->_86B4B0(0x30);
		EntityListClear(ParamWord(node, 0xd8));
		{
			Node* const n6c = ParamNode(node, 0x6c);
			markerOn(n6c, 7);
			SetParamWord(n6c, 0x28, 0);
			markerOn(n6c, 8);
			SetParamWord(n6c, 0x2c, 0);
			markerOn(n6c, 5);
			SetParamWord(n6c, 0x20, 0);
			markerOn(n6c, 6);
			SetParamWord(n6c, 0x24, 0);
		}
		{
			Node* const n48 = ParamNode(node, 0x48);
			SendScript(n48, -5, nullptr);
			if (bail())
				return;
			SendScript(n48, -3, nullptr);
			if (bail())
				return;
			if (n48)
				n48->_86A250(0x49, nullptr);
			if (bail())
				return;
			markerOn(n48, 0x1c);
			SetParamWord(n48, 0xb8, 0);
			markerOn(n48, 0x1a);
			SetParamWord(n48, 0xa8, 0);
			SendScript(n48, -82, nullptr);
			if (bail())
				return;
		}
		{
			Node* const n4c = ParamNode(node, 0x4c);
			SendScript(n4c, -4, nullptr);
			if (bail())
				return;
			markerOn(n4c, 5);
			SetParamWord(n4c, 0x20, 1);
			if (n4c)
				static_cast<AnimLayer*>(n4c)->SetIsFrozen(false);
			SendScript(ParamNode(node, 0x64), -7, nullptr);
			if (bail())
				return;
		}
		{
			Node* const n64 = ParamNode(node, 0x64);
			markerOn(n64, 0xa);
			SetParamWord(n64, 0x40, 0);
			SendScript(ParamNode(node, 0x6c), -9, nullptr);
			if (bail())
				return;
			if (Node* const n58 = ParamNode(node, 0x58))
				n58->TriggerGlobalScript(0x11f, nullptr);
			if (bail())
				return;
		}
		auto pollSetClear = [&](Node* target, const uint32_t propId) {
			uint32_t word = 0;
			if (target && IsRegisteredNode(target) && target->m_ScriptEntity)
			{
				target->GetScriptEntityPropertyValue((const int)propId, (uint8_t*)&word);
				target->_86BB80(propId, &word);
			}
			EntityListClear(word);
			return word;
		};
		{
			Node* const n54 = ParamNode(node, 0x54);
			uint32_t zero = 0;
			if (n54)
				n54->AddScriptProperty(2, &zero);
			pollSetClear(n54, 0x8a5);
			if (n54)
				n54->TriggerGlobalScript(0x93, nullptr);
			if (bail())
				return;
		}
		{
			Node* const n58 = ParamNode(node, 0x58);
			uint32_t zero = 0;
			if (n58)
				n58->AddScriptProperty(0x2b, &zero);
			pollSetClear(n58, 0x11a9);
			pollSetClear(n58, 0x8a5);
			pollSetClear(n58, 0x8a1);
			if (n58)
				n58->AddScriptProperty(0x58, &zero);
		}
		{
			Node* const n68 = ParamNode(node, 0x68);
			markerOn(n68, 0x2a);
			SetParamWord(n68, 0x144, 0);
			markerOn(n68, 0x33);
			SetParamWord(n68, 0x1ac, 0);
			markerOn(n68, 0x29);
			SetParamWord(n68, 0x140, 0);
			uint32_t zero = 0;
			SendScript(n68, -14, &zero);
			if (bail())
				return;
			markerOn(n68, 4);
			SetParamWord(n68, 0x34, 0);
			markerOn(n68, 0x75);
			SetParamWord(n68, 0x328, 0);
			if (ParamWord(CacheScriptNode, 0x2b4) == 0)
			{
				Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
				if (tBuiltin)
					tBuiltin->GetZeroVector(zeroVec);
				SendScript(ParamNode(node, 0x48), -19, &zeroVec);
			}
			else
			{
				uint32_t buf[1] = { ParamWord(CacheScriptNode, 0x2b4) };
				SendScript(ParamNode(node, 0x48), -20, buf);
			}
			if (bail())
				return;
			Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			node->SetPos(zeroVec);
			node->_86B4B0(0x38);
			SetParamWord(node, 0x10c, 0);
			if (ParamWord(node, 0x24) != 0)
			{
				//  Native @0x5C83E7/@0x5C8437: both 0xFC markers
				//  are on the Cache node (ecx = [0xA3B58C]).
				if (CacheScriptNode)
					CacheScriptNode->_86B4B0(0xfc);
				uint32_t indexWord = 0;
				if (Node* const p24 = ParamNode(node, 0x24))
				{
					if (p24->m_ScriptEntity)
						p24->GetScriptEntityPropertyValue(0x2af, (uint8_t*)&indexWord);
				}
				if (EntityListIndexWord(ParamWord(CacheScriptNode, 0x470), (int)indexWord) != 0)
				{
					if (CacheScriptNode)
						CacheScriptNode->_86B4B0(0xfc);
					uint32_t idxWord = 0;
					if (Node* const p24 = ParamNode(node, 0x24))
					{
						if (p24->m_ScriptEntity)
							p24->GetScriptEntityPropertyValue(0x2af, (uint8_t*)&idxWord);
					}
					Node* const idxNode = (Node*)(uintptr_t)EntityListIndexWord(ParamWord(CacheScriptNode, 0x470), (int)idxWord);
					uint32_t pollADA = 0;
					if (idxNode && IsRegisteredNode(idxNode) && idxNode->m_ScriptEntity)
						idxNode->GetScriptEntityPropertyValue(0xada, (uint8_t*)&pollADA);
					node->_86B4B0(0x38);
					SetParamWord(node, 0x10c, pollADA);
					node->_86B4B0(0x39);
					SetParamWord(node, 0x110, ParamWord(node, 0x10c));
				}
			}
			node->_86B4B0(0x1c);
			SetParamWord(ParamNode(node, 0x28), 0x78, 0xffffd8f0);
		}
	}

	// Native 0x5C88F0 (method id 0x164, thread Handler_5C3DB0),
	// 0x5C88F0-0x5C8903 (tail jmp) (objdump). Purpose: run
	// Helper_5C7E50, then the DecreaseStateMessageCount tail.
	static void State_5C88F0(ScriptThread* t, void*)
	{
		Trace("[character_root] state 0x5C88F0\n");
		Helper_5C7E50(t, 0);
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C87B0 (method id 0x1DA, thread Handler_5C3060),
	// 0x5C87B0-0x5C8868 ret (objdump). Purpose: widen traverse
	// distance to 100.0f (SetTraverseDistance @0x500BF0,
	// 0x42C80000 bits) on this node and its params[0x50] node.
	// params[0x14]==7 -> TriggerGlobalScript(0x32F) on this
	// node, Decrease tail. params[0x1C] != 0 -> Helper_5C7E50
	// (saved bail), then send -4 {this node word} to Cache254
	// params[0x40] node. Else send -4 {this node word} to
	// Cache params[0x27C] node. Decrease tail.
	static void State_5C87B0(ScriptThread* t, void*)
	{
		Trace("[character_root] state 0x5C87B0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		node->SetTraverseDistance(100.0f);
		if (Node* const target = ParamNode(node, 0x50))
			target->SetTraverseDistance(100.0f);
		if (ParamWord(node, 0x14) == 7)
		{
			node->TriggerGlobalScript(0x32f, nullptr);
		}
		else if (ParamWord(node, 0x1c) != 0)
		{
			ScriptThread::CurrentScriptNode = node;
			Helper_5C7E50(t, 0);
			if (!t->HasSavedCallStack())
			{
				uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
				SendScript(ParamNode(ParamNode(CacheScriptNode, 0x254), 0x40), -4, buf);
			}
		}
		else
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
			SendScript(ParamNode(CacheScriptNode, 0x27c), -4, buf);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C8870 (method id 0x167, thread Handler_5C3DB0),
	// 0x5C8870-0x5C88DE ret (objdump). Purpose: store *args
	// word0 to params[0x20] (unconditionally, before the
	// tests); marker(4) precedes it. Bail to the Decrease
	// tail when params[0x14]==7, *args != 0, or
	// params[0x40] != 0. Otherwise Helper_5C7E50 (saved bail),
	// then Helper_62E110-equivalent disable of this node
	// under CommonScriptNode (native @0x62E140 with
	// CurrentScriptNode=Common and buf={this node word}).
	// Decrease tail.
	static void State_5C8870(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C8870\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(4);
		SetParamWord(node, 0x20, ArgWord(args));
		if (ParamWord(node, 0x14) == 7 || ArgWord(args) != 0 || ParamWord(node, 0x40) != 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_5C7E50(t, 0);
		if (t->HasSavedCallStack())
		{
			t->DecreaseStateMessageCount();
			return;
		}
		{
			int slot = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(t, &slot);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C1560-0x5C158D ret (helper called from
	// State_5C3670 with ecx = this node and a float stack arg;
	// objdump). Purpose: CollisionSphere::SetRadius shape
	// (character_physic_ctrl SetRadius_571980 precedent):
	// StoreProperty(10, &field50, tNUMBER), field50 = value,
	// and when the quad-tree pointer at +0x30 is set,
	// AuxQuadTree::Refresh (@0x8A2EE0) on it.
	static void Helper_5C1560(Node* target, float value)
	{
		if (!target)
			return;
		float* field = reinterpret_cast<float*>(reinterpret_cast<char*>(target) + 0x50);
		target->StoreProperty(10, field, tNUMBER);
		*field = value;
		if (target->m_QuadTree)
			target->m_QuadTree->Refresh();
	}

	// Native 0x5C3670 (method id 0x13A, thread Handler_5C3060),
	// 0x5C3670-0x5C3DAF ret (REA pseudocode + objdump).
	// Purpose: wire the character's child controller nodes:
	// Helper_62E110 enable of this node under Common
	// (buf {this node}); saved bail; GetUserType (@0x48F390)
	// | 0x100000 -> SetUserType on this node; then the
	// FindNode_Impl chain on this node (each followed by a
	// saved bail, marker on this node, store to params):
	// "Animation"->0x50 (0x10), "GamePivot"->0x7C (0x1B),
	// "MoveCtrl"->0x48 (0xE), "BoneCtrl"->0x5C (0x13),
	// "TargetCtrl"->0x28 (6), "CameraCtrl"->0x60 (0x14),
	// "ActionCtrl"->0x4C (0xF), "Navigator"->0x54 (0x11),
	// "FaceCtrl"->0x9C (0x23), "AICtrl"->0x58 (0x12); when
	// this node is the Common84 player node: marker(0x76)
	// on Cache and Cache params[0x258] = Common84 node's
	// params[0x58] word; "CombatCtrl"->0x64 (0x15),
	// "PhysicCtrl"->0x68 (0x16), "WeaponCtrl"->0x6C (0x17),
	// "SoundCtrl"->0x70 (0x18), "TriggerCtrl"->0x74 (0x19),
	// "Probe"->0x78 (0x1A), "Shadow_BIP"->0x90 (0x20),
	// "Shadow_Right_Calf"->0x94 (0x21),
	// "Shadow_Left_Calf"->0x98 (0x22); marker(0),
	// params[0x10]=0; marker(0x1D), params[0x84] = Cache268
	// node's params[0x20] word; "GoodieCtrl"->0x88 (0x1E),
	// "PowerUpCtrl"->0x8C (0x1F). Then marker(0x26) + op3
	// clear of params[0xA8]; when params[0x50] != 0:
	// marker(0x26), op9-push params[0x50] node into the
	// params[0xA8] list, and walk its children
	// (first-child +0x44, sibling +0x34): HasPropertyId(
	// Cache[0x118]) hits get marker(0x26) + op9-push.
	// Parent name == "Resources" (GetName @0x48C3E0 on
	// [node+0x40], tSTRING op1 equality) -> marker(3),
	// params[0x1C]=1. Helper_5C1560(this, 2.0f);
	// SetFadeThreshold(0x3DF5C28F) x2 + SetShouldSlowFade(1)
	// on this node, same trio on params[0x50] node;
	// SetLodThreshold(0x3E3851EC) on both; marker(0x25),
	// params[0xA4]=1.0f; marker(0x30), op3 clear of
	// params[0xD8]. Player node only: SetIsBoneControl(1)
	// on params[0x50] node, marker(0xC), params[0x40]=1,
	// SetSpeedMultiplier(Cache[0x5A0] bits) on params[0x48]
	// node; else SetSpeedMultiplier(Cache[0x5A4] bits) on
	// params[0x48] node. Finally SetSpeedMultiplier(same
	// word) on params[0x4C] node. Decrease tail.
	static void State_5C3670(ScriptThread* t, void*)
	{
		Trace("[character_root] state 0x5C3670\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		auto bail = [&]() { return t->HasSavedCallStack(); };
		{
			int slot = (int)(uintptr_t)node;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(t, &slot);
		}
		auto findStore = [&](const char* name, const uint32_t marker, const int off) -> bool {
			int fa[2] = { 0, (int)(uintptr_t)name };
			node->FindNode_Impl(fa);
			node->_86B4B0(marker);
			SetParamWord(node, off, (uint32_t)fa[0]);
			return !bail();
		};
		if (bail())
			goto tail;
		ScriptThread::CurrentScriptNode = node;
		node->SetUserType(node->GetUserType() | 0x100000);
		if (!findStore("Animation", 0x10, 0x50)) goto tail;
		if (!findStore("GamePivot", 0x1b, 0x7c)) goto tail;
		if (!findStore("MoveCtrl", 0xe, 0x48)) goto tail;
		if (!findStore("BoneCtrl", 0x13, 0x5c)) goto tail;
		if (!findStore("TargetCtrl", 6, 0x28)) goto tail;
		if (!findStore("CameraCtrl", 0x14, 0x60)) goto tail;
		if (!findStore("ActionCtrl", 0xf, 0x4c)) goto tail;
		if (!findStore("Navigator", 0x11, 0x54)) goto tail;
		if (!findStore("FaceCtrl", 0x23, 0x9c)) goto tail;
		if (!findStore("AICtrl", 0x12, 0x58)) goto tail;
		if (node == (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84))
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0x76);
			SetParamWord(CacheScriptNode, 0x258, ParamWord(ParamNode(CommonScriptNode, 0x84), 0x58));
		}
		if (!findStore("CombatCtrl", 0x15, 0x64)) goto tail;
		if (!findStore("PhysicCtrl", 0x16, 0x68)) goto tail;
		if (!findStore("WeaponCtrl", 0x17, 0x6c)) goto tail;
		if (!findStore("SoundCtrl", 0x18, 0x70)) goto tail;
		if (!findStore("TriggerCtrl", 0x19, 0x74)) goto tail;
		if (!findStore("Probe", 0x1a, 0x78)) goto tail;
		if (!findStore("Shadow_BIP", 0x20, 0x90)) goto tail;
		if (!findStore("Shadow_Right_Calf", 0x21, 0x94)) goto tail;
		if (!findStore("Shadow_Left_Calf", 0x22, 0x98)) goto tail;
		node->_86B4B0(0);
		SetParamWord(node, 0x10, 0);
		{
			const uint32_t word268 = ParamWord(ParamNode(CacheScriptNode, 0x268), 0x20);
			node->_86B4B0(0x1d);
			SetParamWord(node, 0x84, word268);
		}
		if (!findStore("GoodieCtrl", 0x1e, 0x88)) goto tail;
		if (!findStore("PowerUpCtrl", 0x1f, 0x8c)) goto tail;
		node->_86B4B0(0x26);
		EntityListClear(ParamWord(node, 0xa8));
		if (ParamWord(node, 0x50) != 0)
		{
			node->_86B4B0(0x26);
			{
				uint32_t word = ParamWord(node, 0xa8);
				const uint32_t value = ParamWord(node, 0x50);
				DataType* const listType = (DataType*)GlobalScriptsArray[65];
				if (listType && word)
				{
					int* pp[2] = { (int*)(uintptr_t)value, (int*)&word };
					listType->PerformOperation(9, pp);
				}
			}
			for (Node* child = ParamNode(node, 0x50) ? ParamNode(node, 0x50)->m_FirstChild : nullptr; child; child = child->m_NextSibling)
			{
				int ga[2] = { 0, (int)ParamWord(CacheScriptNode, 0x118) };
				if (child->m_ScriptEntity)
					child->HasPropertyId(ga);
				if (ga[0] != 0)
				{
					node->_86B4B0(0x26);
					uint32_t word = ParamWord(node, 0xa8);
					DataType* const listType = (DataType*)GlobalScriptsArray[65];
					if (listType && word)
					{
						int* pp[2] = { (int*)(uintptr_t)(uint32_t)(uintptr_t)child, (int*)&word };
						listType->PerformOperation(9, pp);
					}
				}
			}
		}
		{
			const char* parentName = nullptr;
			if (node->m_Parent && IsRegisteredNode(node->m_Parent))
				parentName = node->m_Parent->GetName();
			if (parentName && std::strcmp(parentName, "Resources") == 0)
			{
				node->_86B4B0(3);
				SetParamWord(node, 0x1c, 1);
			}
		}
		Helper_5C1560(node, 2.0f);
		{
			float fadeBits;
			const uint32_t fadeWord = 0x3df5c28f;
			std::memcpy(&fadeBits, &fadeWord, sizeof(fadeBits));
			node->SetFadeThreshold(fadeBits);
			node->SetFadeThreshold(fadeBits);
			node->SetShouldSlowFade(true);
			if (Node* const anim = ParamNode(node, 0x50))
			{
				anim->SetFadeThreshold(fadeBits);
				anim->SetFadeThreshold(fadeBits);
				anim->SetShouldSlowFade(true);
			}
			float lodBits;
			const uint32_t lodWord = 0x3e3851ec;
			std::memcpy(&lodBits, &lodWord, sizeof(lodBits));
			node->SetLodThreshold(lodBits);
			if (Node* const anim = ParamNode(node, 0x50))
				anim->SetLodThreshold(lodBits);
		}
		node->_86B4B0(0x25);
		{
			const float one = 1.0f;
			if (node->m_Parameters)
				*reinterpret_cast<float*>(&node->m_Parameters[0xa4 / sizeof(uint32_t)]) = one;
		}
		node->_86B4B0(0x30);
		EntityListClear(ParamWord(node, 0xd8));
		{
			uint32_t speedWord = 0;
			if (node == (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84))
			{
				if (Node* const anim = ParamNode(node, 0x50))
					static_cast<Character*>(anim)->SetIsBoneControl(true);
				node->_86B4B0(0xc);
				SetParamWord(node, 0x40, 1);
				speedWord = ParamWord(CacheScriptNode, 0x5a0);
				if (Node* const moveCtrl = ParamNode(node, 0x48))
				{
					float f;
					std::memcpy(&f, &speedWord, sizeof(f));
					static_cast<AnimLayer*>(moveCtrl)->SetSpeedMultiplier(f);
				}
			}
			else
			{
				speedWord = ParamWord(CacheScriptNode, 0x5a4);
				if (Node* const moveCtrl = ParamNode(node, 0x48))
				{
					float f;
					std::memcpy(&f, &speedWord, sizeof(f));
					static_cast<AnimLayer*>(moveCtrl)->SetSpeedMultiplier(f);
				}
			}
			if (Node* const actionCtrl = ParamNode(node, 0x4c))
			{
				float f;
				std::memcpy(&f, &speedWord, sizeof(f));
				static_cast<AnimLayer*>(actionCtrl)->SetSpeedMultiplier(f);
			}
		}
	tail:
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C2DD0-0x5C305A ret (helper called from
	// State_5C4EA0 with (thread, &buf{out,args[1]});
	// REA pseudocode + objdump receiver tracking).
	// Purpose: snap this character's shared probe to the
	// args[1] node's world position and report success in
	// *out (buf[0]): GetSharedProbe (@0x88C790) on this node
	// -> probe; bail when saved. TriggerGlobalScript(0xB8)
	// on the probe node; bail when saved. GetWorldPos
	// (@0x88CA80) on buf[1] node -> vec; copy vec, zero its
	// w, SetPos (@0x88D6C0) on the probe node. Probe field
	// +0xF0 = 0.5f; bail when saved. Setter 0xF3 = 1.5f on
	// the probe node; *(probe+0xC8) = 1; *(uint*)(probe+
	// 0xE8) = Common params[0xD0] | Common params[0xBC];
	// bail when saved. TriggerScript(0x3A,0x3A,{this node
	// word}) on the probe node; bail when saved.
	// TriggerScript(0x44,0xAE,null) on it; bail when saved.
	// ConvertVecToWorld (@0x88C900 wrapper) on buf[1] owner
	// for {0,2,0} -> conv1 and {0,0.5,0} -> conv2 (bails
	// between). TriggerScript(0x47,0xB1,{out,-1,conv1,
	// conv2}) on the probe node: result word nonzero ->
	// marker(10) on this node, params[0x38] =
	// *(probe raw +0x80), *out = 0; else *out = 1.
	static void Helper_5C2DD0(ScriptThread* t, uint32_t* outSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters || !outSlot)
			return;
		CollisionProbe* probe = nullptr;
		node->GetSharedProbe(&probe);
		Node* const probeNode = reinterpret_cast<Node*>(probe);
		auto bail = [&]() { return t->HasSavedCallStack(); };
		if (bail())
			return;
		if (probeNode)
			probeNode->TriggerGlobalScript(0xb8, nullptr);
		if (bail())
			return;
		Node* const arg1Node = (Node*)(uintptr_t)outSlot[1];
		Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
		if (arg1Node && IsRegisteredNode(arg1Node))
			arg1Node->GetWorldPos(pos);
		{
			Vector4f setPos = pos;
			setPos.a = 0.0f;
			if (probeNode)
				probeNode->SetPos(setPos);
		}
		if (probe)
			*reinterpret_cast<float*>(reinterpret_cast<char*>(probe) + 0xf0) = 0.5f;
		if (bail())
			return;
		{
			const float f15 = 1.5f;
			if (probeNode)
				probeNode->CallPropertySetter(0xf3, &f15);
		}
		if (probe)
		{
			*reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(probe) + 0xc8) = 1;
			*reinterpret_cast<uint32_t*>(reinterpret_cast<char*>(probe) + 0xe8) =
				ParamWord(CommonScriptNode, 0xd0) | ParamWord(CommonScriptNode, 0xbc);
		}
		if (bail())
			return;
		{
			uint32_t buf[1] = { (uint32_t)(uintptr_t)node };
			if (probeNode)
				probeNode->TriggerScript(0x3a, 0x3a, (const uint8_t*)buf);
		}
		if (bail())
			return;
		if (probeNode)
			probeNode->TriggerScript(0x44, 0xae, nullptr);
		if (bail())
			return;
		auto convertToWorld = [&](const float inY, float* out3) {
			Vector4f inVec(0.0f, inY, 0.0f, 0.0f);
			Vector4f outVec = inVec;
			if (arg1Node && IsRegisteredNode(arg1Node))
				arg1Node->ConvertToWorldSpace(outVec, inVec);
			const float* of = reinterpret_cast<const float*>(&outVec);
			out3[0] = of[0];
			out3[1] = of[1];
			out3[2] = of[2];
		};
		float conv1[3] = {};
		convertToWorld(2.0f, conv1);
		if (bail())
			return;
		float conv2[3] = {};
		convertToWorld(0.5f, conv2);
		if (bail())
			return;
		uint32_t buf[8] = { 0, 0xffffffff,
		                    *reinterpret_cast<const uint32_t*>(&conv1[0]),
		                    *reinterpret_cast<const uint32_t*>(&conv1[1]),
		                    *reinterpret_cast<const uint32_t*>(&conv1[2]),
		                    *reinterpret_cast<const uint32_t*>(&conv2[0]),
		                    *reinterpret_cast<const uint32_t*>(&conv2[1]),
		                    *reinterpret_cast<const uint32_t*>(&conv2[2]) };
		if (probeNode)
			probeNode->TriggerScript(0x47, 0xb1, (const uint8_t*)buf);
		if (buf[0] != 0)
		{
			node->_86B4B0(10);
			SetParamWord(node, 0x38, probe ? *reinterpret_cast<const uint32_t*>(reinterpret_cast<const char*>(probe) + 0x80) : 0);
			outSlot[0] = 0;
			return;
		}
		outSlot[0] = 1;
	}

	// Native 0x5C4EA0 (method id 0x168, thread Handler_5C3DB0),
	// 0x5C4EA0-0x5C4ED4 ret (objdump). Purpose: run
	// Helper_5C2DD0 with buf {0, args[1]} and store its
	// out word into *args. Decrease tail.
	static void State_5C4EA0(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C4EA0\n");
		uint32_t buf[2] = { 0, args ? reinterpret_cast<const uint32_t*>(args)[1] : 0 };
		Helper_5C2DD0(t, buf);
		if (args)
			reinterpret_cast<uint32_t*>(args)[0] = buf[0];
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C76F0 (method id 0x36C, thread Handler_5C3DB0),
	// 0x5C76F0-0x5C7B8F ret (REA pseudocode). Purpose: when
	// *args word equals the physic node's params[0x144] or
	// [0x140] word (a pending impulse token), fold the
	// velocity delta {phys[0xD0..D8] - phys[0xA4..AC]} (frame
	// locals16-18) back into both vec3s (markers 0x1A/0x1D
	// on this node), then clear phys params[0x144] (0x2A),
	// [0x140] (0x29) and [0x1AC] (0x33). Decrease tail.
	static void State_5C76F0(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C76F0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const physic = ParamNode(node, 0x68);
		auto physFloat = [&](const int off) -> float {
			const uint32_t bits = ParamWord(physic, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto setPhysFloat = [&](const int off, const float value) {
			if (physic && physic->m_Parameters)
				*reinterpret_cast<float*>(&physic->m_Parameters[off / sizeof(uint32_t)]) = value;
		};
		if (physic && args && (ArgWord(args) == ParamWord(physic, 0x144) || ArgWord(args) == ParamWord(physic, 0x140)))
		{
			float& d0 = reinterpret_cast<float&>(t->CurrentLocalSlot(16));
			float& d1 = reinterpret_cast<float&>(t->CurrentLocalSlot(17));
			float& d2 = reinterpret_cast<float&>(t->CurrentLocalSlot(18));
			d0 = physFloat(0xd0) - physFloat(0xa4);
			d1 = physFloat(0xd4) - physFloat(0xa8);
			d2 = physFloat(0xd8) - physFloat(0xac);
			//  Native markers 0x1A/0x1D/0x2A/0x29/0x33 all run
			//  on the params[0x68] (physic) node.
			if (physic)
				physic->_86B4B0(0x1a);
			setPhysFloat(0xa4, d0 + physFloat(0xa4));
			setPhysFloat(0xa8, d1 + physFloat(0xa8));
			setPhysFloat(0xac, d2 + physFloat(0xac));
			if (physic)
				physic->_86B4B0(0x1d);
			setPhysFloat(0xd0, d0 + physFloat(0xd0));
			setPhysFloat(0xd4, d1 + physFloat(0xd4));
			setPhysFloat(0xd8, d2 + physFloat(0xd8));
			if (physic)
				physic->_86B4B0(0x2a);
			SetParamWord(physic, 0x144, 0);
			if (physic)
				physic->_86B4B0(0x29);
			SetParamWord(physic, 0x140, 0);
			if (physic)
				physic->_86B4B0(0x33);
			SetParamWord(physic, 0x1ac, 0);
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C1590-0x5C1C1E ret (helper called from
	// Handler_5C3DB0 and State_5C53B0's sibling paths with
	// (thread, 0); REA pseudocode). Purpose: ease the
	// character's follow height params[0x110] toward the
	// params[0x10C] target by MoveCtrl/physic state, then
	// SetPos the character to pos.y + params[0x110] when it
	// changed. Branches (marker(0x39) on this node at each
	// params[0x110] write): physic params[0x294]==1 ->
	// params[0x110]=0, shared tail. MoveCtrl (params[0x48])
	// params[0x6C] in {1,0x35,0x12}: params[0x110] +=
	// TimePassed*0.4, clamped to params[0x10C]*0.5. ==0x37:
	// params[0x110] -= TimePassed*0.1, floored at
	// params[0x10C]*1.3. ==0x34: params[0x110] -=
	// TimePassed*0.1, floored at params[0x10C] (its pos
	// compare always passes -- same pos read twice -- so it
	// returns after the params[0x110] update). Else:
	// params[0x10C]*1.02 <= params[0x110] -> params[0x110]
	// -= TimePassed*0.4 floored at params[0x10C]; else
	// params[0x110] += TimePassed*0.1; shared tail. Shared
	// tail (LAB_005C1807): pos = GetPos; targetY =
	// params[0x110] + pos.y; re-read pos; equal -> return;
	// else SetPos({pos.x, targetY, pos.z, 0}) (LAB_005C1BE4).
	static void Helper_5C1590(ScriptThread*, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		auto paramsFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto setParamsFloat = [&](Node* n, const int off, const float value) {
			if (n && n->m_Parameters)
				*reinterpret_cast<float*>(&n->m_Parameters[off / sizeof(uint32_t)]) = value;
		};
		auto sharedTail = [&]() {
			Vector4f pos(0.0f, 0.0f, 0.0f, 0.0f);
			node->GetPos(pos);
			const float targetY = paramsFloat(node, 0x110) + pos.y;
			Vector4f pos2(0.0f, 0.0f, 0.0f, 0.0f);
			node->GetPos(pos2);
			if (pos2.y == targetY)
				return;
			pos2.y = targetY;
			pos2.a = 0.0f;
			node->SetPos(pos2);
		};
		Node* const physic = ParamNode(node, 0x68);
		if (ParamWord(physic, 0x294) == 1)
		{
			node->_86B4B0(0x39);
			SetParamWord(node, 0x110, 0);
			sharedTail();
			return;
		}
		const uint32_t moveState = ParamWord(ParamNode(node, 0x48), 0x6c);
		if (moveState == 1 || moveState == 0x35 || moveState == 0x12)
		{
			node->_86B4B0(0x39);
			float f = Scene::TimePassed * 0.4f + paramsFloat(node, 0x110);
			setParamsFloat(node, 0x110, f);
			if (paramsFloat(node, 0x10c) * 0.5f < f)
			{
				node->_86B4B0(0x39);
				setParamsFloat(node, 0x110, paramsFloat(node, 0x10c) * 0.5f);
			}
			sharedTail();
			return;
		}
		if (moveState == 0x37)
		{
			node->_86B4B0(0x39);
			float f = paramsFloat(node, 0x110) - Scene::TimePassed * 0.1f;
			setParamsFloat(node, 0x110, f);
			if (f < paramsFloat(node, 0x10c) * 1.3f)
			{
				node->_86B4B0(0x39);
				setParamsFloat(node, 0x110, paramsFloat(node, 0x10c) * 1.3f);
			}
			sharedTail();
			return;
		}
		if (moveState == 0x34)
		{
			node->_86B4B0(0x39);
			float f = paramsFloat(node, 0x110) - Scene::TimePassed * 0.1f;
			setParamsFloat(node, 0x110, f);
			if (f < paramsFloat(node, 0x10c))
			{
				node->_86B4B0(0x39);
				setParamsFloat(node, 0x110, paramsFloat(node, 0x10c));
			}
			//  Native compares two consecutive GetPos reads
			//  (equal -- no SetPos between them) and returns.
			return;
		}
		{
			const float scaled = paramsFloat(node, 0x10c) * 1.02f;
			const float cur = paramsFloat(node, 0x110);
			if (scaled < cur || scaled == cur)
			{
				node->_86B4B0(0x39);
				float f = cur - Scene::TimePassed * 0.4f;
				setParamsFloat(node, 0x110, f);
				if (f < paramsFloat(node, 0x10c))
				{
					node->_86B4B0(0x39);
					setParamsFloat(node, 0x110, paramsFloat(node, 0x10c));
				}
			}
			else
			{
				node->_86B4B0(0x39);
				setParamsFloat(node, 0x110, Scene::TimePassed * 0.1f + cur);
			}
		}
		sharedTail();
	}

	// Native 0x5C1C90-0x5C2DC9 ret (helper called from
	// Handler_5C3DB0 gate 0x11 and State_5C53B0's *args==0
	// path with (thread, 0); REA pseudocode + objdump
	// receiver tracking). Purpose: advance the physic
	// step timer and blend the character position/orient.
	// When physic68 params[0x1F8] == 0: return. marker(0x3D),
	// params[0x120]=0. Physic294==3: send -20 (null) to the
	// physic node; vecA = phys[0xA4..AC], vecB =
	// phys[0xB0..BC], word 1; send -18 {vecA,vecB,1} to the
	// physic node; marker(0x2B), params[0xBC..C4] =
	// phys[0xA4..AC] re-read; return. Else Helper_5C1590;
	// step = phys[0x84] float, flag local20 = 0. Accumulate
	// params[0xB4] (physic48-node params[0x8C] float *
	// TimePassed when params[0xB8]==0, marker(0x29) first);
	// while step <= params[0xB4]: marker(0x29), params[0xB4]
	// -= step, send -20 to physic node (saved bail return),
	// marker(0x32), params[0xE0]++, flag = 1. params[0xB8]
	// != 0 path (twice-checked after the first path too):
	// marker(0x2A), params[0xB8]=0, marker(0x29),
	// params[0xB4] -= step, send -20, marker(0x32),
	// params[0xE0]++, flag = 1, floor params[0xB4] at 0
	// (marker(0x29) before the zero store). alpha = clamp01
	// (params[0xD4] * params[0xB4]). Branch physic144==0 or
	// MoveCtrl48 params[0x6C]==0x2B: marker(0x34) on this
	// node; pos lerp params[0xF4..FC] = physD0..D8*alpha +
	// physA4..AC*(1-alpha); quat slerp (@0x46C070) scratch
	// (native result slots are overwritten with the
	// identity quat below -- dead stores, modelled
	// skipped); marker(0x33), params[0xE4..F0] = {0,0,0,1}.
	// Else: conv1 = ConvertToWorldSpace(physic node,
	// phys[0x174..17C]) (@0x88C900), conv2 =
	// ConvertToWorldSpace(phys144 node, phys[0x180..188]);
	// marker(0x34); params[0xF4..FC] = conv2*alpha +
	// conv1*(1-alpha); saved bail; GetWorldOrient
	// (@0x88CAE0) on phys144 node + two quat multiplies +
	// slerp scratch (dead as above); marker(0x33),
	// params[0xE4..F0] = {0,0,0,1}. When physic294 != 3:
	// buf {params[F4..FC], 0,0,1.0f-bits, params108>0?0:flag,
	// 0} send -18 to physic node (saved bail); Current =
	// this node; Helper_5C1590 (saved bail). Finally
	// marker(0x2B), params[0xBC..C4] = params[0xF4..FC];
	// flag==0 -> marker(0x36), params[0x104]=1.
	static void Helper_5C1C90(ScriptThread* t, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
			return;
		Node* const physic = ParamNode(node, 0x68);
		if (!physic || ParamWord(physic, 0x1f8) == 0)
			return;
		auto bail = [&]() { return t->HasSavedCallStack(); };
		auto physFloat = [&](const int off) -> float {
			const uint32_t bits = ParamWord(physic, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		node->_86B4B0(0x3d);
		SetParamWord(node, 0x120, 0);
		if (ParamWord(physic, 0x294) == 3)
		{
			SendScript(physic, -20, nullptr);
			if (bail())
				return;
			uint32_t buf[8] = {
				ParamWord(physic, 0xa4), ParamWord(physic, 0xa8), ParamWord(physic, 0xac),
				ParamWord(physic, 0xb0), ParamWord(physic, 0xb4), ParamWord(physic, 0xb8),
				ParamWord(physic, 0xbc), 1,
			};
			SendScript(physic, -18, buf);
			if (bail())
				return;
			node->_86B4B0(0x2b);
			SetParamWord(node, 0xbc, ParamWord(physic, 0xa4));
			SetParamWord(node, 0xc0, ParamWord(physic, 0xa8));
			SetParamWord(node, 0xc4, ParamWord(physic, 0xac));
			return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_5C1590(t, 0);
		if (bail())
			return;
		const float step = physFloat(0x84);
		uint32_t flag = 0;
		auto stepOnce = [&]() -> bool {
			node->_86B4B0(0x29);
			float cur;
			{
				const uint32_t bits = ParamWord(node, 0xb4);
				std::memcpy(&cur, &bits, sizeof(cur));
			}
			cur -= step;
			if (node->m_Parameters)
				*reinterpret_cast<float*>(&node->m_Parameters[0xb4 / sizeof(uint32_t)]) = cur;
			SendScript(physic, -20, nullptr);
			if (bail())
				return false;
			node->_86B4B0(0x32);
			SetParamWord(node, 0xe0, ParamWord(node, 0xe0) + 1);
			flag = 1;
			if (cur <= 0.0f && cur != 0.0f)
			{
				node->_86B4B0(0x29);
				SetParamWord(node, 0xb4, 0);
			}
			return true;
		};
		if (ParamWord(node, 0xb8) == 0)
		{
			//  Native @0x5C1E84..@0x5C1E8F: the move speed is the C++
			//  AnimLayer::SpeedMultiplier field at node+0x8C of the move
			//  controller (the field SetSpeedMultiplier/@0x5010A0 writes),
			//  not the script parameter at offset 0x8C (which is zero).
			float moveF = 0.0f;
			{
				Node* const moveCtrl = ParamNode(node, 0x48);
				if (AnimLayer* const anim = moveCtrl ? dynamic_cast<AnimLayer*>(moveCtrl) : nullptr)
					moveF = anim->GetSpeedMultiplier();
			}
			const float add = moveF * Scene::TimePassed;
			node->_86B4B0(0x29);
			{
				float cur;
				const uint32_t bits = ParamWord(node, 0xb4);
				std::memcpy(&cur, &bits, sizeof(cur));
				cur += add;
				if (node->m_Parameters)
					*reinterpret_cast<float*>(&node->m_Parameters[0xb4 / sizeof(uint32_t)]) = cur;
			}
			while (step <= [&]() {
				float v;
				const uint32_t bits = ParamWord(node, 0xb4);
				std::memcpy(&v, &bits, sizeof(v));
				return v;
			}())
			{
				node->_86B4B0(0x29);
				{
					float cur;
					const uint32_t bits = ParamWord(node, 0xb4);
					std::memcpy(&cur, &bits, sizeof(cur));
					cur -= step;
					if (node->m_Parameters)
						*reinterpret_cast<float*>(&node->m_Parameters[0xb4 / sizeof(uint32_t)]) = cur;
				}
				SendScript(physic, -20, nullptr);
				if (bail())
					return;
				node->_86B4B0(0x32);
				SetParamWord(node, 0xe0, ParamWord(node, 0xe0) + 1);
				flag = 1;
			}
		}
		else
		{
			node->_86B4B0(0x2a);
			SetParamWord(node, 0xb8, 0);
			if (!stepOnce())
				return;
		}
		if (ParamWord(node, 0xb8) != 0)
		{
			node->_86B4B0(0x2a);
			SetParamWord(node, 0xb8, 0);
			if (!stepOnce())
				return;
		}
		float alpha;
		{
			float d4;
			const uint32_t bits = ParamWord(node, 0xd4);
			std::memcpy(&d4, &bits, sizeof(d4));
			float b4;
			const uint32_t bits2 = ParamWord(node, 0xb4);
			std::memcpy(&b4, &bits2, sizeof(b4));
			alpha = d4 * b4;
			if (alpha > 1.0f)
				alpha = 1.0f;
		}
		auto convertVec = [&](Node* owner, const float* in3, float* out3) {
			Vector4f inVec(in3[0], in3[1], in3[2], 0.0f);
			Vector4f outVec = inVec;
			if (owner && IsRegisteredNode(owner))
				owner->ConvertToWorldSpace(outVec, inVec);
			const float* of = reinterpret_cast<const float*>(&outVec);
			out3[0] = of[0];
			out3[1] = of[1];
			out3[2] = of[2];
		};
		if (ParamWord(physic, 0x144) == 0 || ParamWord(ParamNode(node, 0x48), 0x6c) == 0x2b)
		{
			node->_86B4B0(0x34);
			const float inv = 1.0f - alpha;
			const float lerp[3] = {
				physFloat(0xd0) * alpha + physFloat(0xa4) * inv,
				physFloat(0xd4) * alpha + physFloat(0xa8) * inv,
				physFloat(0xd8) * alpha + physFloat(0xac) * inv,
			};
			SetParamWord(node, 0xf4, *reinterpret_cast<const uint32_t*>(&lerp[0]));
			SetParamWord(node, 0xf8, *reinterpret_cast<const uint32_t*>(&lerp[1]));
			SetParamWord(node, 0xfc, *reinterpret_cast<const uint32_t*>(&lerp[2]));
			node->_86B4B0(0x33);
			SetParamWord(node, 0xe4, 0);
			SetParamWord(node, 0xe8, 0);
			SetParamWord(node, 0xec, 0);
			SetParamWord(node, 0xf0, 0x3f800000);
		}
		else
		{
			const float in1[3] = { physFloat(0x174), physFloat(0x178), physFloat(0x17c) };
			float conv1[3] = {};
			convertVec(physic, in1, conv1);
			const float in2[3] = { physFloat(0x180), physFloat(0x184), physFloat(0x188) };
			float conv2[3] = {};
			convertVec(ParamNode(physic, 0x144), in2, conv2);
			node->_86B4B0(0x34);
			const float inv = 1.0f - alpha;
			const float lerp[3] = {
				conv2[0] * alpha + conv1[0] * inv,
				conv2[1] * alpha + conv1[1] * inv,
				conv2[2] * alpha + conv1[2] * inv,
			};
			SetParamWord(node, 0xf4, *reinterpret_cast<const uint32_t*>(&lerp[0]));
			SetParamWord(node, 0xf8, *reinterpret_cast<const uint32_t*>(&lerp[1]));
			SetParamWord(node, 0xfc, *reinterpret_cast<const uint32_t*>(&lerp[2]));
			if (bail())
				return;
			//  Native: GetWorldOrient on the phys144 node +
			//  quat multiply chain + slerp scratch (dead:
			//  overwritten with the identity quat below).
			node->_86B4B0(0x33);
			SetParamWord(node, 0xe4, 0);
			SetParamWord(node, 0xe8, 0);
			SetParamWord(node, 0xec, 0);
			SetParamWord(node, 0xf0, 0x3f800000);
		}
		if (ParamWord(physic, 0x294) != 3)
		{
			uint32_t buf[8] = {
				ParamWord(node, 0xf4), ParamWord(node, 0xf8), ParamWord(node, 0xfc),
				0, 0, 0x3f800000,
				([&]() -> uint32_t {
					float f108;
					const uint32_t bits108 = ParamWord(node, 0x108);
					std::memcpy(&f108, &bits108, sizeof(f108));
					return (f108 > 0.0f) ? 0 : flag;
				}()),
				0,
			};
			SendScript(physic, -18, buf);
			if (bail())
				return;
			ScriptThread::CurrentScriptNode = node;
			Helper_5C1590(t, 0);
			if (bail())
				return;
		}
		node->_86B4B0(0x2b);
		SetParamWord(node, 0xbc, ParamWord(node, 0xf4));
		SetParamWord(node, 0xc0, ParamWord(node, 0xf8));
		SetParamWord(node, 0xc4, ParamWord(node, 0xfc));
		if (flag == 0)
		{
			node->_86B4B0(0x36);
			SetParamWord(node, 0x104, 1);
		}
	}

	// Native 0x5C7E00 (method id 0x2ED, thread Handler_5C3DB0),
	// 0x5C7E00-0x5C7E40 (tail jmp) (objdump). Purpose: when
	// params[0x114] == 0: marker(0x3A) on this node,
	// params[0x114]=1, clear Sleeping + deadline -1.
	// Decrease tail either way.
	static void State_5C7E00(ScriptThread* t, void*)
	{
		Trace("[character_root] state 0x5C7E00\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (ParamWord(node, 0x114) == 0)
		{
			if (node)
				node->_86B4B0(0x3a);
			SetParamWord(node, 0x114, 1);
			t->ClearSleepingAndFrameWait();
		}
		t->DecreaseStateMessageCount();
	}

	// Native 0x5C53B0 (method id 0x1CE, thread Handler_5C3DB0),
	// 0x5C53B0-0x5C76F0 ret (REA pseudocode + objdump receivers).
	// Purpose: orient/position the character from the
	// MoveCtrl (params[0x48]) MotionLayer track. *args==0 ->
	// Helper_5C1C90, Decrease. Else slot2=1; poll4 on
	// params[0x58] node -> slot3; nonzero -> GetLod
	// (@0x501080) on MoveCtrl node > 6 && not player ->
	// slot2=0. slot2==0 -> Decrease. Token = physic[0x144]
	// -> slot11; token==0 -> Decrease. ConvertToWorldSpace
	// (@0x88C900, owner = physic node) of phys[0x158..160]
	// -> convLocal; SetWorldEndPos (@0x543B40) on MoveCtrl
	// with {conv,0}; saved bail -> Decrease. GetWorldOrient
	// (@0x88CAE0) on token node -> tokQ (slots12-15);
	// saved bail. Branch MoveCtrl params[0x34]==0:
	// endPos = GetWorldEndPos (@0x4CF6E0) on MoveCtrl;
	// _86A250(0x4F, endPosBuf) on MoveCtrl; prod1 =
	// tokQ * physVec4{164,168,16C,170}; SetWorldEndOrient
	// (@0x543B80) prod1 on MoveCtrl -- wait, native order:
	// prod1 computed and stored via SetWorldEndOrient
	// BEFORE the endPos reads in the disassembly layout
	// (Ghidra groups the calls); the port follows the
	// Ghidra call order: SetWorldEndPos, orient read,
	// prod1+SetWorldEndOrient, end reads. endOrient =
	// GetWorldEndOrient (@0x4CF710) on MoveCtrl;
	// _86A250(0x45, vec45Buf) on MoveCtrl -> vec45;
	// _86A250(0x50, vec50Buf) on MoveCtrl -> vec50;
	// diff = vec45 - vec50 (xyz); quat2 = conj(prod1) *
	// endOrient; conjNorm2 = conj(normalize(quat2));
	// quat3 = conjNorm2 * diffQuat{diff,0}; quat4 = quat3
	// * quat2; resultPos = endPos - quat4.xyz -> slots4-6;
	// saved bail checks between. _86A250(0x51, {resultPos,
	// 0}) on MoveCtrl; _86A250(0x4F, {diff,0}) on MoveCtrl;
	// endOrient2 = GetWorldEndOrient on MoveCtrl;
	// quat5 = conj(diffQuat) * endOrient2; quat6 =
	// resultPosQuat{resultPos,0} * quat5 -> slots7-10.
	// Else branch: startPos = GetWorldStartPos (@0x522FD0)
	// on MoveCtrl; startOrient = GetWorldStartOrient
	// (@0x523040) on MoveCtrl; _86A250(0x50, vec50Buf);
	// _86A250(0x44, vec44Buf) (same buf); diff = vec50 -
	// vec44; conjNormStart = conj(normalize(startOrient));
	// quat3 = conjNormStart * diffQuat; quat4 =
	// startOrient * quat3; resultPos = startPos +
	// quat4.xyz -> slots4-6; saved bail; _86A250(0x51,
	// {startPos,0}) on MoveCtrl; endOrient2 =
	// GetWorldEndOrient on MoveCtrl; quat5 =
	// resultPosQuat * endOrient2 -> slots7-10.
	// Common tail: saved bail; posCopy = slots4-6;
	// marker(0x1A) physic[0xA4..AC] = posCopy; marker(0x1D)
	// physic[0xD0..D8] = posCopy; quatCopy = slots7-10;
	// marker(0x1E) physic[0xDC..E8] = quatCopy; delta =
	// (physic[0xD0..D8] - posCopy) / phys[0x84];
	// marker(0x23) physic[0x108..110] = delta; SetPos
	// ({posCopy,0}) on this node; marker(0x61)
	// physic[0x2A4..2AC] = posCopy; SetOrient(quatCopy) on
	// this node. Decrease tail. Quat products use the
	// standard (x,y,z,w) Hamilton form the native inline
	// expressions expand to (operand orders verified
	// against the Ghidra slot expressions).
	static void State_5C53B0(ScriptThread* t, void* args)
	{
		Trace("[character_root] state 0x5C53B0\n");
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!t || !node || !node->m_Parameters)
		{
			if (t)
				t->DecreaseStateMessageCount();
			return;
		}
		auto bail = [&]() { return t->HasSavedCallStack(); };
		auto slotF = [&](const int index) -> float& {
			return reinterpret_cast<float&>(t->CurrentLocalSlot(index));
		};
		auto paramFloat = [&](Node* n, const int off) -> float {
			const uint32_t bits = ParamWord(n, off);
			float f;
			std::memcpy(&f, &bits, sizeof(f));
			return f;
		};
		auto setParamFloat = [&](Node* n, const int off, const float value) {
			if (n && n->m_Parameters)
				*reinterpret_cast<float*>(&n->m_Parameters[off / sizeof(uint32_t)]) = value;
		};
		struct Quat { float x, y, z, w; };
		auto quatMul = [&](const Quat& a, const Quat& b) -> Quat {
			return {
				a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
				a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
				a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
				a.w * b.w - (a.x * b.x + a.y * b.y + a.z * b.z),
			};
		};
		auto quatConjNormalize = [&](const Quat& q) -> Quat {
			const float inv = 1.0f / std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
			return { -q.x * inv, -q.y * inv, -q.z * inv, q.w * inv };
		};
		float resultPos[3] = {};
		Quat resultQuat{};
		Quat tokQ{};
		Quat prod1;
		Node* const physic = ParamNode(node, 0x68);
		Node* const moveCtrlNode = ParamNode(node, 0x48);
		auto* const moveCtrl = static_cast<MotionLayer*>(moveCtrlNode);
		if (ArgWord(args) == 0)
		{
			Helper_5C1C90(t, 0);
			t->DecreaseStateMessageCount();
			return;
		}
		t->CurrentLocalSlot(2) = 1;
		uint32_t poll4 = 0;
		PollEntityProp_869E80(ParamNode(node, 0x58), 4, poll4);
		t->CurrentLocalSlot(3) = (int)poll4;
		if (poll4 != 0)
		{
			//  Native @0x5C542A: GetLod (@0x501080) runs on
			//  the params[0x58] poll result, not MoveCtrl.
			Node* const lodNode = (Node*)(uintptr_t)poll4;
			const int lod = static_cast<int>(lodNode->GetLod());
			const bool isPlayer = node == (Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84);
			if (lod > 6 && !isPlayer)
				t->CurrentLocalSlot(2) = 0;
		}
		if (t->CurrentLocalSlot(2) == 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		const uint32_t token = ParamWord(physic, 0x144);
		t->CurrentLocalSlot(11) = (int)token;
		if (token == 0)
		{
			t->DecreaseStateMessageCount();
			return;
		}
		Node* const tokenNode = (Node*)(uintptr_t)token;
		auto convertToWorld = [&](Node* owner, const float* in3, float* out3) {
			Vector4f inVec(in3[0], in3[1], in3[2], 0.0f);
			Vector4f outVec = inVec;
			if (owner && IsRegisteredNode(owner))
				owner->ConvertToWorldSpace(outVec, inVec);
			const float* of = reinterpret_cast<const float*>(&outVec);
			out3[0] = of[0];
			out3[1] = of[1];
			out3[2] = of[2];
		};
		float conv[3] = {};
		{
			const float in3[3] = { paramFloat(physic, 0x158), paramFloat(physic, 0x15c), paramFloat(physic, 0x160) };
			convertToWorld(physic, in3, conv);
		}
		if (moveCtrl)
		{
			Vector4f endPosVec(conv[0], conv[1], conv[2], 0.0f);
			moveCtrl->SetWorldEndPos(endPosVec);
		}
		if (bail())
			goto tail;
		{
			Orientation orient;
			if (tokenNode && IsRegisteredNode(tokenNode))
				tokenNode->GetWorldOrient(reinterpret_cast<int*>(&orient));
			tokQ = { orient.x, orient.y, orient.z, orient.w };
			slotF(12) = tokQ.x;
			slotF(13) = tokQ.y;
			slotF(14) = tokQ.z;
			slotF(15) = tokQ.w;
		}
		//  Native @0x5C584F sets the world end orientation before
		//  the params[0x34] branch test at @0x5C585A.
		{
			const Quat physVec4 = { paramFloat(physic, 0x164), paramFloat(physic, 0x168), paramFloat(physic, 0x16c), paramFloat(physic, 0x170) };
			prod1 = quatMul(tokQ, physVec4);
			if (moveCtrl)
			{
				const Orientation prodOrient(prod1.w, prod1.x, prod1.y, prod1.z);
				moveCtrl->SetWorldEndOrient(prodOrient);
			}
		}
		if (ParamWord(moveCtrlNode, 0x34) == 0)
		{
			Vector4f endPosVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (moveCtrl)
				moveCtrl->GetWorldEndPos(endPosVec);
			const float* ep = reinterpret_cast<const float*>(&endPosVec);
			const float endPos[3] = { ep[0], ep[1], ep[2] };
			if (moveCtrlNode)
				moveCtrlNode->_86A250(0x4f, &endPosVec);
			Orientation endOrient{};
			if (moveCtrl)
				moveCtrl->GetWorldEndOrient(endOrient);
			const Quat endQ = { endOrient.x, endOrient.y, endOrient.z, endOrient.w };
			float vec45[4] = {};
			if (moveCtrlNode)
				moveCtrlNode->_86A250(0x45, vec45);
			float vec50[4] = {};
			if (moveCtrlNode)
				moveCtrlNode->_86A250(0x50, vec50);
			const Quat diffQ = { vec45[0] - vec50[0], vec45[1] - vec50[1], vec45[2] - vec50[2], 0.0f };
			const Quat conjProd = { -prod1.x, -prod1.y, -prod1.z, prod1.w };
			const Quat quat2 = quatMul(conjProd, endQ);
			const Quat conjNorm = quatConjNormalize(quat2);
			const Quat quat3 = quatMul(conjNorm, diffQ);
			const Quat quat4 = quatMul(quat3, quat2);
			resultPos[0] = endPos[0] - quat4.x;
			resultPos[1] = endPos[1] - quat4.y;
			resultPos[2] = endPos[2] - quat4.z;
			slotF(4) = resultPos[0];
			slotF(5) = resultPos[1];
			slotF(6) = resultPos[2];
			if (bail())
				goto tail;
			{
				float buf4[4] = { resultPos[0], resultPos[1], resultPos[2], 0.0f };
				if (moveCtrlNode)
					moveCtrlNode->_86A250(0x51, buf4);
			}
			if (moveCtrlNode)
				moveCtrlNode->_86A250(0x4f, const_cast<float*>(reinterpret_cast<const float*>(&diffQ)));
			Orientation endOrient2{};
			if (moveCtrl)
				moveCtrl->GetWorldEndOrient(endOrient2);
			const Quat endQ2 = { endOrient2.x, endOrient2.y, endOrient2.z, endOrient2.w };
			const Quat conjDiff = { -diffQ.x, -diffQ.y, -diffQ.z, diffQ.w };
			const Quat quat5 = quatMul(conjDiff, endQ2);
			const Quat resultPosQ = { resultPos[0], resultPos[1], resultPos[2], 0.0f };
			resultQuat = quatMul(resultPosQ, quat5);
		}
		else
		{
			Vector4f startPosVec(0.0f, 0.0f, 0.0f, 0.0f);
			if (moveCtrl)
				moveCtrl->GetWorldStartPos(startPosVec);
			const float* sp = reinterpret_cast<const float*>(&startPosVec);
			const float startPos[3] = { sp[0], sp[1], sp[2] };
			Orientation startOrient{};
			if (moveCtrl)
				moveCtrl->GetWorldStartOrient(startOrient);
			const Quat startQ = { startOrient.x, startOrient.y, startOrient.z, startOrient.w };
			float vec50[4] = {};
			if (moveCtrlNode)
				moveCtrlNode->_86A250(0x50, vec50);
			float vec44[4] = {};
			if (moveCtrlNode)
				moveCtrlNode->_86A250(0x44, vec44);
			const Quat diffQ = { vec50[0] - vec44[0], vec50[1] - vec44[1], vec50[2] - vec44[2], 0.0f };
			const Quat conjNorm = quatConjNormalize(startQ);
			const Quat quat3 = quatMul(conjNorm, diffQ);
			const Quat quat4 = quatMul(startQ, quat3);
			resultPos[0] = startPos[0] + quat4.x;
			resultPos[1] = startPos[1] + quat4.y;
			resultPos[2] = startPos[2] + quat4.z;
			slotF(4) = resultPos[0];
			slotF(5) = resultPos[1];
			slotF(6) = resultPos[2];
			if (bail())
				goto tail;
			{
				float buf4[4] = { startPos[0], startPos[1], startPos[2], 0.0f };
				if (moveCtrlNode)
					moveCtrlNode->_86A250(0x51, buf4);
			}
			Orientation endOrient2{};
			if (moveCtrl)
				moveCtrl->GetWorldEndOrient(endOrient2);
			const Quat endQ2 = { endOrient2.x, endOrient2.y, endOrient2.z, endOrient2.w };
			const Quat resultPosQ = { resultPos[0], resultPos[1], resultPos[2], 0.0f };
			resultQuat = quatMul(resultPosQ, endQ2);
		}
		slotF(7) = resultQuat.x;
		slotF(8) = resultQuat.y;
		slotF(9) = resultQuat.z;
		slotF(10) = resultQuat.w;
		if (!bail())
		{
			//  Native markers 0x1A/0x1D/0x1E/0x23/0x61 all run on
			//  the params[0x68] (physic) node (ecx = [esi+0x68]).
			if (physic)
				physic->_86B4B0(0x1a);
			setParamFloat(physic, 0xa4, slotF(4));
			setParamFloat(physic, 0xa8, slotF(5));
			setParamFloat(physic, 0xac, slotF(6));
			if (physic)
				physic->_86B4B0(0x1d);
			setParamFloat(physic, 0xd0, slotF(4));
			setParamFloat(physic, 0xd4, slotF(5));
			setParamFloat(physic, 0xd8, slotF(6));
			if (physic)
				physic->_86B4B0(0x1e);
			setParamFloat(physic, 0xdc, slotF(7));
			setParamFloat(physic, 0xe0, slotF(8));
			setParamFloat(physic, 0xe4, slotF(9));
			setParamFloat(physic, 0xe8, slotF(10));
			{
				const float inv = 1.0f / paramFloat(physic, 0x84);
				const float delta[3] = {
					(paramFloat(physic, 0xd0) - slotF(4)) * inv,
					(paramFloat(physic, 0xd4) - slotF(5)) * inv,
					(paramFloat(physic, 0xd8) - slotF(6)) * inv,
				};
				if (physic)
					physic->_86B4B0(0x23);
				setParamFloat(physic, 0x108, delta[0]);
				setParamFloat(physic, 0x10c, delta[1]);
				setParamFloat(physic, 0x110, delta[2]);
			}
			{
				Vector4f posVec(slotF(4), slotF(5), slotF(6), 0.0f);
				node->SetPos(posVec);
				if (physic)
					physic->_86B4B0(0x61);
				setParamFloat(physic, 0x2a4, slotF(4));
				setParamFloat(physic, 0x2a8, slotF(5));
				setParamFloat(physic, 0x2ac, slotF(6));
				Orientation orient;
				orient.x = slotF(7);
				orient.y = slotF(8);
				orient.z = slotF(9);
				orient.w = slotF(10);
				node->SetOrient(orient);
			}
		}
	tail:
		t->DecreaseStateMessageCount();
	}

	//  All 23 paired states and both thread handlers are
	//  ported above (2026-12-13, TOD-GOG.exe census: handler
	//  0x5C3060 is natively the park shape; handler 0x5C3DB0
	//  is the full 29-state dispatcher). No stubs remain in
	//  this file.

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_root", "NodeSpatial", false, true);
		
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, (char*)"6", 0);
		inst->AddMember(0x2a8, nullptr, 0);
		inst->AddMember(0x15c4, (char*)"false", 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0xad9, nullptr, 0);
		inst->AddMember(0x638, (char*)"0", 0);
		inst->AddMember(0x15c5, (char*)"true", 0);
		inst->AddMember(0x154f, nullptr, 0);
		inst->AddMember(0x62a, (char*)"1", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		inst->AddMember(0x15c6, (char*)"0.000000", 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x6c1, nullptr, 0);
		inst->AddMember(0x69f, nullptr, 0);
		inst->AddMember(0x62c, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0xa27, nullptr, 0);
		inst->AddMember(0x623, nullptr, 0);
		inst->AddMember(0xad5, nullptr, 0);
		inst->AddMember(0x698, nullptr, 0);
		inst->AddMember(0x6be, nullptr, 0);
		inst->AddMember(0x62d, nullptr, 0);
		inst->AddMember(0x7ad, nullptr, 0);
		inst->AddMember(0x9e2, nullptr, 0);
		inst->AddMember(0xadb, nullptr, 0);
		inst->AddMember(0x1306, nullptr, 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x6ac, nullptr, 0);
		inst->AddMember(0x8d2, nullptr, 0);
		inst->AddMember(0xad4, nullptr, 0);
		inst->AddMember(0x15c7, nullptr, 0);
		inst->AddMember(0x15c8, nullptr, 0);
		inst->AddMember(0x6b7, nullptr, 0);
		inst->AddMember(0x75c, nullptr, 0);
		inst->AddMember(0xd50, nullptr, 0);
		inst->AddMember(0x15c9, nullptr, 0);
		inst->AddMember(0x2c2, nullptr, 0);
		inst->AddMember(0x15ca, (char*)"100.000000", 0);
		inst->AddMember(0x779, nullptr, 0);
		inst->AddMember(0xae7, nullptr, 0);
		inst->AddMember(0x15cb, nullptr, 0);
		inst->AddMember(0xa3d, (char*)"-1", 0);
		inst->AddMember(0x639, nullptr, 0);
		inst->AddMember(0x15cc, (char*)"false", 0);
		inst->AddMember(0x15cd, nullptr, 0);
		inst->AddMember(0xa3c, nullptr, 0);
		inst->AddMember(0xa70, nullptr, 0);
		inst->AddMember(0x15ce, (char*)"0", 0);
		inst->AddMember(0x15cf, nullptr, 0);
		inst->AddMember(0x15d0, nullptr, 0);
		inst->AddMember(0x15d1, nullptr, 0);
		inst->AddMember(0x15d2, (char*)"true", 0);
		inst->AddMember(0x15d3, nullptr, 0);
		inst->AddMember(0xada, (char*)"0.000000", 0);
		inst->AddMember(0x154a, (char*)"0.000000", 0);
		inst->AddMember(0xf6, (char*)"true", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x15d4, (char*)"false", 0);
		inst->AddMember(0x15d5, (char*)"0", 0);
		//  field_60 = Handler_5C3060 (@5C8958 store observed).
		inst->SetField60(&Handler_5C3060);

		//  Method registration (@0x5C8D6D-@0x5C8F62, objdump
		//  census 2026-12-13): (id, handler, native state).
		inst->AddMethod(0xD7, &Handler_5C3DB0, &State_5C4F40);
		inst->AddMethod(0x13A, &Handler_5C3060, &State_5C3670);
		inst->AddMethod(0x13C, &Handler_5C3060, &State_5C30E0);
		inst->AddMethod(0x161, &Handler_5C3060, &State_5C84F0);
		inst->AddMethod(0x164, &Handler_5C3DB0, &State_5C88F0);
		inst->AddMethod(0x167, &Handler_5C3DB0, &State_5C8870);
		inst->AddMethod(0x168, &Handler_5C3DB0, &State_5C4EA0);
		inst->AddMethod(0x1CE, &Handler_5C3DB0, &State_5C53B0);
		inst->AddMethod(0x1D7, &Handler_5C3060, &State_5C32A0);
		inst->AddMethod(0x1DA, &Handler_5C3060, &State_5C87B0);
		inst->AddMethod(0x1E7, &Handler_5C3060, &State_5C3210);
		inst->AddMethod(0x278, &Handler_5C3DB0, &State_5C4F20);
		inst->AddMethod(0x2C7, &Handler_5C3060, &State_5C3610);
		inst->AddMethod(0x2E7, &Handler_5C3DB0, &State_5C7C00);
		inst->AddMethod(0x2ED, &Handler_5C3DB0, &State_5C7E00);
		inst->AddMethod(0x30D, &Handler_5C3DB0, &State_5C4F00);
		inst->AddMethod(0x31F, &Handler_5C3DB0, &State_5C7C70);
		inst->AddMethod(0x324, &Handler_5C3DB0, &State_5C7B90);
		inst->AddMethod(0x32F, &Handler_5C3DB0, &State_5C4EE0);
		inst->AddMethod(0x339, &Handler_5C3DB0, &State_5C7D30);
		inst->AddMethod(0x34A, &Handler_5C3060, &State_5C32E0);
		inst->AddMethod(0x36C, &Handler_5C3DB0, &State_5C76F0);
		inst->AddMethod(0x42F, &Handler_5C3060, &State_5C3640);

		//  Local registration (@0x5C8F67-@0x5C90B2, objdump
		//  census 2026-12-13; globals: A3CEE0=tEntity,
		//  A3CEB8=tINTEGER, A3CEC0=tNUMBER, A3CEC4=tTRUTH,
		//  A3CEB4=tVECTOR, A3CE98=tQUATERNION).
		inst->AddLocal(&Handler_5C3060, tEntity);
		inst->AddLocal(&Handler_5C3060, tINTEGER);
		inst->AddLocal(&Handler_5C3060, tEntity);
		inst->AddLocal(&Handler_5C3DB0, tINTEGER);
		inst->AddLocal(&Handler_5C3DB0, tINTEGER);
		inst->AddLocal(&Handler_5C3DB0, tTRUTH);
		inst->AddLocal(&Handler_5C3DB0, tEntity);
		inst->AddLocal(&Handler_5C3DB0, tVECTOR);
		inst->AddLocal(&Handler_5C3DB0, tQUATERNION);
		inst->AddLocal(&Handler_5C3DB0, tEntity);
		inst->AddLocal(&Handler_5C3DB0, tQUATERNION);
		inst->AddLocal(&Handler_5C3DB0, tVECTOR);
		inst->AddLocal(&Handler_5C3DB0, tINTEGER);
		inst->AddLocal(&Handler_5C3DB0, tNUMBER);
		inst->AddLocal(&Handler_5C3DB0, tINTEGER);
		inst->AddLocal(&Handler_5C3DB0, tTRUTH);
		inst->AddLocal(&Handler_5C3DB0, tNUMBER);
		inst->AddLocal(&Handler_5C3DB0, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

character_root::Create();