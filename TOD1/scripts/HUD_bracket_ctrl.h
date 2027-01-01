//  Ported members (decoded from TOD-GOG.exe):
//    ctor @0x698520, Handler_696320 @0x696320, Handler_696390 @0x696390,
//    Handler_6963E0 @0x6963E0, State_696450 @0x696450,
//    Helper_697460 @0x697460, State_697300 @0x697300,
//    State_697350 @0x697350, State_697390 @0x697390,
//    State_6973D0 @0x6973D0, State_697400 @0x697400,
//    State_697430 @0x697430, State_698480 @0x698480,
//    State_6984D0 @0x6984D0; unregistered callees Local_6964F0,
//    Local_6965C0, Local_6966A0, Local_6966C0, Local_6967A0,
//    Helper_6962F0, Local_6968B0, Local_697710, Local_698180.
//
//  HUD bracket controller: resolves Center/Center_Distance and the
//  four bracket nodes, orients them around the current node, and
//  drives them with the two scalar arguments of methods 0x4D1/0x4D2
//  (placement + opacity-style 0x4F sends) and 0x4D3 (aim + distance
//  fade). Ctor registers 8 members, 9 methods and 3 locals.
//  GlobalScriptsArray slot for this class is 348 (@0xA3BD14).
class HUD_bracket_ctrl : public Scriptbaked
{
public:
	//  Purpose: read the Node* stored at a node's parameters byteOffset
	//  (null-guarded; native dereferences directly).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? (Node*)(uintptr_t)node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: nullptr;
	}

	//  Purpose: park tail of Handler_696320/Handler_6963E0 (native park
	//  blocks): state 1, Sleeping set / SleepRealTime cleared, sleep
	//  deadline -1; the GetSceneTime read is unconditional because the
	//  guard tests bit 25 after it was just cleared (@0x48CD00).
	static void ParkTail(ScriptThread* thread)
	{
		thread->GetSceneTime();
		thread->SetCurrentStackState(1);
		thread->MarkSleepingNoFrameWait();
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy): bail when
	//  Common params+0x88 is set or target null; else SetFlags(flags & 0xFFE).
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

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail when
	//  target == CurrentScriptNode params+0x84, params+0x88 != 0, or
	//  target null; else SetFlags((flags & 0xFFE) | 1).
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

	//  Purpose: poll one entity property word (@0x869E80 thunk).
	static void PollWord_869E80(Node* node, const uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to the
	//  target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: Model::SetActiveTextureSet (@0x884150) body replicated
	//  against the Model layout slot at +0x64 (vehicle_placeholder
	//  precedent): when changed, StoreProperty(11, &old, tINTEGER),
	//  store the new set, set m_Id._3.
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

	//  Purpose: float sine polynomial (@0x465AA0; target_dummy_root
	//  precedent): sign/fold by pi, tiny-angle shortcut, else
	//  sign * r * poly(r^2).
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

	//  Purpose: float cosine (@0x4659A0): sinf(x + pi/2) via Helper_465AA0.
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: indexed word of a GlobalScriptsArray[65] list object
	//  (native stride idiom): row = *(list+4)+4 array, element =
	//  row[stride * index] with stride = listObject[0x24]. Null-guarded
	//  port-side (native dereferences directly). indexWords is the
	//  already-scaled word index (stride * logical index, or plain
	//  stride for element 1 in Helper_697460's mode-1 branch).
	static uint32_t ListElemWord(const uint32_t listWord, const uint32_t indexWords)
	{
		if (!listWord || !GlobalScriptsArray[65])
			return 0;
		const uint32_t* const row = *(const uint32_t* const*)((const char*)(uintptr_t)listWord + 0x04);
		const uint32_t* const array = row ? *(const uint32_t* const*)((const char*)row + 0x04) : nullptr;
		return array ? array[indexWords] : 0;
	}

	static uint32_t ListStride()
	{
		return GlobalScriptsArray[65] ? *(const uint32_t*)((const char*)GlobalScriptsArray[65] + 0x24) : 0;
	}

	//  Purpose: unregistered bit helper @0x6962F0 (thiscall, node in
	//  ecx, byte arg on the stack): set bit 7 of the word at node+0x108
	//  to (arg & 1) and set bit 3 of the byte at node+0x14.
	static void Helper_6962F0(Node* node, const int flag)
	{
		if (!node)
			return;
		uint32_t* const word = (uint32_t*)((char*)node + 0x108);
		*word = (*word & ~0x80u) | ((uint32_t)(flag & 1) << 7);
		*(uint8_t*)((char*)node + 0x14) |= 0x08;
	}

	//  Purpose: thread handler @0x696320 (field_60; handler for method
	//  0x13A and the nullptr local): state 0 parks, states 1/2 gate
	//  pop(2) when a saved callstack ref exists (-1 releases, 1 returns,
	//  otherwise parks), any other state releases. No stack-size change.
	static void Handler_696320(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->CurrentStackState())
		{
		case 0:
			ParkTail(thread);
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
			ParkTail(thread);
			return;
		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: thread handler @0x696390 (handler for method 0x495 and
	//  the nullptr local): state 0 sets state 1 and sleeps -1.0f real
	//  time (@0x48F2E0 with 0xBF800000); states 1/2 gate pop(2) when a
	//  saved ref exists (1 returns) and otherwise release; any other
	//  state releases. No stack-size change.
	static void Handler_696390(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int state = thread->CurrentStackState();
		if (state == 0)
		{
			thread->SetCurrentStackState(1);
			thread->SetSleepTime(-1.0f, false);
			return;
		}
		if ((state == 1 || state == 2) && thread->HasCallStackRef())
		{
			if (thread->PopFromStackAndSetCurrent(2) == 1)
				return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: thread handler @0x6963E0 (handler for methods
	//  0x48D/0x492/0x493/0x494/0x4D1/0x4D2/0x4D3 and the nullptr
	//  local): same park shape as Handler_696320.
	static void Handler_6963E0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		switch (thread->CurrentStackState())
		{
		case 0:
			ParkTail(thread);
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
			ParkTail(thread);
			return;
		default:
			thread->PopFromCallstack();
			return;
		}
	}

	//  Purpose: state for method 0x493 (@0x696450): send script -3
	//  (@0x869E60) with {*args float} to the params+0x14, +0x18, +0x20
	//  and +0x1C nodes (in that native order), bailing to the
	//  DecreaseStateMessageCount tail whenever the thread gains a
	//  saved callstack ref after a send (checked after the first
	//  three sends, as native).
	static void State_696450(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const parameters = node->m_Parameters;
		float value = 0.0f;
		if (args)
			value = *(const float*)args;
		const int offsets[4] = {0x14, 0x18, 0x20, 0x1C};
		for (int i = 0; i < 4; ++i)
		{
			SendScript869E60((Node*)(uintptr_t)parameters[offsets[i] / sizeof(uint32_t)], -3, &value);
			if (i < 3 && thread->HasCallStackRef())
				break;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered placement helper @0x6964F0 (called by
	//  State_697430 with (thread, &argsFloat), and by Local_697710):
	//  with v = *valuePtr, SetPos {0, v, 0, 0} on params+0x14,
	//  {0, -v, 0, 0} on params+0x18, {v, 0, 0, 0} on params+0x1C and
	//  {0, -v, 0, 0} on params+0x20 of the current node.
	static void Local_6964F0(ScriptThread*, float* valuePtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !valuePtr)
			return;
		const float value = *valuePtr;
		uint32_t* const parameters = node->m_Parameters;
		if (Node* const target = (Node*)(uintptr_t)parameters[0x14 / sizeof(uint32_t)])
			target->SetPos(Vector4f(0.0f, value, 0.0f, 0.0f));
		if (Node* const target = (Node*)(uintptr_t)parameters[0x18 / sizeof(uint32_t)])
			target->SetPos(Vector4f(0.0f, -value, 0.0f, 0.0f));
		if (Node* const target = (Node*)(uintptr_t)parameters[0x1C / sizeof(uint32_t)])
			target->SetPos(Vector4f(value, 0.0f, 0.0f, 0.0f));
		if (Node* const target = (Node*)(uintptr_t)parameters[0x20 / sizeof(uint32_t)])
			target->SetPos(Vector4f(0.0f, -value, 0.0f, 0.0f));
	}

	//  Purpose: unregistered send helper @0x6965C0 (called by
	//  State_697400 with (thread, &argsFloat), and by Local_697710):
	//  _86A250(0x4F, valuePtr) on the params+0x10, +0x0C, +0x14, +0x18,
	//  +0x20 and +0x1C nodes (in that native order), bailing whenever
	//  the thread gains a saved callstack ref after a send (checked
	//  after the first five sends, as native).
	static void Local_6965C0(ScriptThread* thread, float* valuePtr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !valuePtr)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const int offsets[6] = {0x10, 0x0C, 0x14, 0x18, 0x20, 0x1C};
		for (int i = 0; i < 6; ++i)
		{
			if (Node* const target = (Node*)(uintptr_t)parameters[offsets[i] / sizeof(uint32_t)])
				target->_86A250(0x4F, valuePtr);
			if (i < 5 && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: unregistered texture-set helper @0x6966A0 (never
	//  called from the registered states; decoded for completeness):
	//  SetActiveTextureSet(*(unsigned*)args) (@0x884150) on the
	//  current node's params+0x0C node.
	static void Local_6966A0(ScriptThread*, unsigned int* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SetActiveTextureSet_884150(ParamNode(node, 0x0C), args ? *args : 0);
	}

	//  Purpose: unregistered clear-flag walk @0x6966C0 (called by
	//  State_697350 with (thread, nullptr)): Helper_62E110 under
	//  CommonScriptNode on params+0x0C, +0x14, +0x18, +0x1C, +0x20
	//  (in that order), bailing whenever the thread gains a saved
	//  callstack ref (checked after the first four walks, as native).
	static void Local_6966C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const int offsets[5] = {0x0C, 0x14, 0x18, 0x1C, 0x20};
		for (int i = 0; i < 5; ++i)
		{
			int word = (int)parameters[offsets[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &word);
			if (i < 4 && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: unregistered disable-flag walk @0x6967A0 (called by
	//  State_697390 with (thread, nullptr)): Helper_62E140 under
	//  CommonScriptNode on params+0x10, +0x0C, +0x14, +0x18, +0x1C,
	//  +0x20 (in that order), same gating as Local_6966C0.
	static void Local_6967A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const int offsets[6] = {0x10, 0x0C, 0x14, 0x18, 0x1C, 0x20};
		for (int i = 0; i < 6; ++i)
		{
			int word = (int)parameters[offsets[i] / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &word);
			if (i < 5 && thread->HasCallStackRef())
				return;
		}
	}

	//  Purpose: unregistered mode helper @0x697460 (called by
	//  Local_697710/Local_698180 with (thread, modeWords)): when the
	//  Common params+0x84 -> +0x48 node's params+0x6C word equals 43
	//  (0x2B), journal 0xF3 on CacheScriptNode, _86A250(0x45, elem0)
	//  on params+0x10 (elem0 = first word of the Cache params+0x44C
	//  list), gate, then Helper_6962F0(params+0x10, 1) and return.
	//  Otherwise Helper_6962F0(params+0x10, 0), Helper_62E140 the
	//  params+0x10 node under CommonScriptNode (gated), then by
	//  mode = modeWords[0]: mode 1 runs Local_6967A0 on the saved
	//  node (gated), journals 0xF3, _86A250(0x45, elem1) on
	//  params+0x10 (gated) and Helper_62E110s it under Common;
	//  mode 3 (promoted to 4 when modeWords[1] != 0) and all other
	//  modes journal 0xF3 and _86A250(0x45, elem(mode)) on
	//  params+0x14/+0x18/+0x1C/+0x20 in order (each gated), then run
	//  Local_6966C0 on the saved node.
	static void Helper_697460(ScriptThread* thread, int* modeWords)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !modeWords)
			return;
		uint32_t* const parameters = node->m_Parameters;

		uint32_t commonModeWord = 0;
		if (CommonScriptNode && CommonScriptNode->m_Parameters)
		{
			Node* const holder = ParamNode(CommonScriptNode, 0x84);
			Node* const modeNode = ParamNode(holder, 0x48);
			if (modeNode && modeNode->m_Parameters)
				commonModeWord = modeNode->m_Parameters[0x6C / sizeof(uint32_t)];
		}
		const uint32_t cacheList = (CacheScriptNode && CacheScriptNode->m_Parameters)
			? CacheScriptNode->m_Parameters[0x44C / sizeof(uint32_t)] : 0;

		if (commonModeWord == 0x2B)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xF3);
			const uint32_t elem = ListElemWord(cacheList, 0);
			if (Node* const target = ParamNode(node, 0x10))
				target->_86A250(0x45, &elem);
			//  Native re-reads the thread from its saved stack slot
			//  here (the list word overwrote the register); the gate
			//  inspects the same thread object.
			if (thread->HasCallStackRef())
				return;
			Helper_6962F0(ParamNode(node, 0x10), 1);
			return;
		}

		Helper_6962F0(ParamNode(node, 0x10), 0);
		{
			int word = (int)parameters[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &word);
			if (thread->HasCallStackRef())
				return;
		}

		int mode = modeWords[0];
		if (mode == 3 && modeWords[1] != 0)
			mode = 4;

		if (mode == 1)
		{
			ScriptThread::CurrentScriptNode = node;
			Local_6967A0(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xF3);
			const uint32_t elem = ListElemWord(cacheList, ListStride());
			if (Node* const target = ParamNode(node, 0x10))
				target->_86A250(0x45, &elem);
			if (thread->HasCallStackRef())
				return;
			int word = (int)parameters[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &word);
			return;
		}

		const int offsets[4] = {0x14, 0x18, 0x1C, 0x20};
		for (int i = 0; i < 4; ++i)
		{
			if (CacheScriptNode)
				CacheScriptNode->_86B4B0(0xF3);
			const uint32_t elem = ListElemWord(cacheList, ListStride() * (uint32_t)mode);
			if (Node* const target = ParamNode(node, offsets[i]))
				target->_86A250(0x45, &elem);
			if (thread->HasCallStackRef())
				return;
		}
		ScriptThread::CurrentScriptNode = node;
		Local_6966C0(thread, nullptr);
	}

	//  Purpose: one orientation block of Local_6968B0 (native SSE
	//  blocks @0x696AB1/@0x696D44/@0x696FD7): GetOrient the current
	//  node twice into a scratch quat (native slot reuse then folds
	//  the trig temps over it, so the stored orientation is a pure
	//  function of the two angles), then SetOrient on `target` with
	//  {sinB, sinA*cosB - cosA*sinB, cosA*sinB, cosA*cosB} (w,x,y,z)
	//  where A = -pi/2 and B is the block angle (pi/4 Top, 3pi/4
	//  Bottom, pi/2 Right; verified against the native SSE chain).
	static void OrientBlock6968B0(Node* target, const float angleB)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !target)
			return;
		Orientation scratch;
		node->GetOrient(scratch);
		node->GetOrient(scratch);
		const float cosA = Helper_4659A0(-1.5707963705062866f);
		const float sinA = Helper_465AA0(-1.5707963705062866f);
		const float cosB = Helper_4659A0(angleB);
		const float sinB = Helper_465AA0(angleB);
		Orientation out;
		out.w = sinB;
		out.x = sinA * cosB - cosA * sinB;
		out.y = cosA * sinB;
		out.z = cosA * cosB;
		target->SetOrient(out);
	}

	//  Purpose: unregistered initialise helper @0x6968B0 (called by
	//  State_697300 with (thread, &out)): resolve Center (journal 3
	//  -> params+0x10), Center_Distance (2 -> +0x0C), Top_Bracket
	//  (4 -> +0x14), Bottom_Bracket (5 -> +0x18), Left_Bracket
	//  (6 -> +0x1C), Right_Bracket (7 -> +0x20), each gated; rotate
	//  Center and Center_Distance by pi (SetRotationY @0x88E540),
	//  send 0x4C (null) and 0x4F (0.0f) and clear texture set 0 on
	//  both (each step gated); orient Top (B=pi/4), Bottom (B=3pi/4)
	//  and Right (B=pi/2) via OrientBlock6968B0 followed by the same
	//  0x4C/texture/0x4F sends; rotate Left by pi with the same
	//  sends; finally restore CurrentScriptNode, run Local_6967A0
	//  (gated) and set *out = 1. Any set saved callstack ref exits
	//  without setting *out, exactly as native.
	static void Local_6968B0(ScriptThread* thread, int* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const parameters = node->m_Parameters;

		struct FindStep { const char* name; int journal; int offset; };
		const FindStep steps[6] = {
			{"Center", 3, 0x10}, {"Center_Distance", 2, 0x0C},
			{"Top_Bracket", 4, 0x14}, {"Bottom_Bracket", 5, 0x18},
			{"Left_Bracket", 6, 0x1C}, {"Right_Bracket", 7, 0x20} };
		for (int i = 0; i < 6; ++i)
		{
			int findArgs[2] = {0, (int)(uintptr_t)steps[i].name};
			node->FindNode_Impl(findArgs);
			node->_86B4B0(steps[i].journal);
			parameters[steps[i].offset / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			if (thread->HasCallStackRef())
				return;
		}

		const float zeroF = 0.0f;
		auto rotatePiAndSend = [&](Node* target) -> bool {
			if (!target)
				return true;
			target->SetRotationY(3.1415927410125732f);
			target->_86A250(0x4C, nullptr);
			SetActiveTextureSet_884150(target, 0);
			target->_86A250(0x4F, &zeroF);
			return !thread->HasCallStackRef();
		};
		auto sendClear = [&](Node* target) -> bool {
			if (!target)
				return true;
			target->_86A250(0x4C, nullptr);
			SetActiveTextureSet_884150(target, 0);
			target->_86A250(0x4F, &zeroF);
			return !thread->HasCallStackRef();
		};

		Node* const center = ParamNode(node, 0x10);
		Node* const centerDist = ParamNode(node, 0x0C);
		Node* const top = ParamNode(node, 0x14);
		Node* const bottom = ParamNode(node, 0x18);
		Node* const left = ParamNode(node, 0x1C);
		Node* const right = ParamNode(node, 0x20);

		if (!rotatePiAndSend(center))
			return;
		if (!rotatePiAndSend(centerDist))
			return;

		OrientBlock6968B0(top, 0.7853981852531433f);
		if (!sendClear(top))
			return;
		OrientBlock6968B0(bottom, 2.356194496154785f);
		if (!sendClear(bottom))
			return;
		OrientBlock6968B0(right, 1.5707963705062866f);
		if (!sendClear(right))
			return;

		if (!rotatePiAndSend(left))
			return;

		ScriptThread::CurrentScriptNode = node;
		Local_6967A0(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		if (out)
			*out = 1;
	}

	//  Purpose: state for method 0x13A (@0x697300): run Local_6968B0
	//  into a stack out-slot; when it reports success bind
	//  Handler_696320 with Handler_696390 via StoreMethodInformation
	//  (@0x48CE10, field_4 = 0) on the saved node with
	//  GlobalScriptsArray[348]; then DecreaseStateMessageCount.
	static void State_697300(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int out = 0;
		Local_6968B0(thread, &out);
		if (out)
			thread->StoreMethodInformation(&Handler_696320, 0, &Handler_696390, node,
			                               (Scriptbaked*)GlobalScriptsArray[348]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x495 (@0x697350): run Local_6966C0;
	//  when the thread has no saved callstack ref, bind
	//  Handler_696390 with Handler_6963E0 via StoreMethodInformation
	//  (@0x48CDF0, field_4 = -1) on the saved node with
	//  GlobalScriptsArray[348]; tail DecreaseStateMessageCount.
	static void State_697350(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Local_6966C0(thread, nullptr);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_696390, -1, &Handler_6963E0, node,
			                               (Scriptbaked*)GlobalScriptsArray[348]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x48D (@0x697390): run Local_6967A0;
	//  when the thread has no saved callstack ref, bind
	//  Handler_6963E0 with Handler_696390 via StoreMethodInformation
	//  (@0x48CDF0, field_4 = -1) on the saved node with
	//  GlobalScriptsArray[348]; tail DecreaseStateMessageCount.
	static void State_697390(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Local_6967A0(thread, nullptr);
		if (!thread->HasCallStackRef())
			thread->StoreMethodInformation(&Handler_6963E0, -1, &Handler_696390, node,
			                               (Scriptbaked*)GlobalScriptsArray[348]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x494 (@0x6973D0): SetActiveTextureSet
	//  (*args) (@0x884150) on the current node's params+0x0C node,
	//  then tail DecreaseStateMessageCount.
	static void State_6973D0(ScriptThread* thread, void* args)
	{
		const unsigned int value = args ? *(const unsigned int*)args : 0;
		SetActiveTextureSet_884150(ParamNode(ScriptThread::CurrentScriptNode, 0x0C), value);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x4D1 (@0x697400): Local_6965C0 with
	//  &(*args float) in a stack temp, then tail
	//  DecreaseStateMessageCount.
	static void State_697400(ScriptThread* thread, void* args)
	{
		float value = args ? *(const float*)args : 0.0f;
		Local_6965C0(thread, &value);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: state for method 0x4D2 (@0x697430): Local_6964F0 with
	//  &(*args float) in a stack temp, then tail
	//  DecreaseStateMessageCount.
	static void State_697430(ScriptThread* thread, void* args)
	{
		float value = args ? *(const float*)args : 0.0f;
		Local_6964F0(thread, &value);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered aim helper @0x697710 (called by
	//  State_6984D0 with (thread, &args4) where args4 = the four
	//  argument words): Helper_697460 with mode {args[0] == 0 ? 5 : 1}
	//  (gated); TriggerGlobalScript(0x493, &clamp(1.4f - args[2],
	//  0.4f, 1.0f)) on the current node (gated; constants @0x9BE298,
	//  @0x9B74F0); SendScript -3 {0.0f} to params+0x0C (gated);
	//  TriggerGlobalScript(0x2CD, nullptr) on the args[1] node
	//  (gated); poll property 4 on that node for target point P;
	//  GetWorldPos (@0x88CA80) Cache params+0x260 = W; SetPos the
	//  current node to P - normalize(P - W) (zero length leaves the
	//  offset zero) (gated); GetWorldOrient (@0x88CAE0) Cache
	//  params+0x260, SetWorldOrient (@0x88E660) it onto the current
	//  node (gated); GetOrient the current node and SetOrient it to
	//  orient * axisAngleX(-0.5f * args[3]) (cos @0x4659A0 /
	//  sin @0x465AA0 of the half-angle, Hamilton product in wxyz
	//  order, verified against the native SSE chain); journal 1 on
	//  the Common params+0x84 -> +0x5C node, GetWorldPos the deepest
	//  node of its params+0x0C list to E, and Local_6965C0 with
	//  clamp(|P - E|^2 * 0.0004f (@0x9C29BC), 0, 1) (gated, current
	//  node restored first); Local_6964F0 with args[2] (gated);
	//  when args[0] != 0, SendScript -4 {0.3f, 0, 0.05f} to
	//  params+0x0C. Every gate returns immediately, as native.
	static void Local_697710(ScriptThread* thread, const uint32_t* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
			return;
		uint32_t* const parameters = node->m_Parameters;

		int modeWords[2] = {(args[0] == 0) ? 5 : 1, 0};
		Helper_697460(thread, modeWords);
		if (thread->HasCallStackRef())
			return;

		float triggerValue = 1.4f - *(const float*)&args[2];
		if (triggerValue < 0.4f)
			triggerValue = 0.4f;
		else if (triggerValue > 1.0f)
			triggerValue = 1.0f;
		node->TriggerGlobalScript(0x493, &triggerValue);
		if (thread->HasCallStackRef())
			return;

		{
			const float zero = 0.0f;
			SendScript869E60(ParamNode(node, 0x0C), -3, (void*)&zero);
		}
		if (thread->HasCallStackRef())
			return;

		Node* const argNode = (Node*)(uintptr_t)args[1];
		if (argNode)
			argNode->TriggerGlobalScript(0x2CD, nullptr);
		if (thread->HasCallStackRef())
			return;

		Vector4f point;
		{
			uint32_t pollWords[4] = {0, 0, 0, 0};
			PollWord_869E80(argNode, 4, pollWords[0]);
			//  Native polls a 4-vector property: emulate by polling
			//  the word then re-polling is incorrect for vector
			//  properties, so fall back to the raw out buffer poll
			//  below when available. (See PollVec4_869E80.)
			(void)pollWords;
		}
		PollVec4_869E80(argNode, 4, point);
		Vector4f world;
		if (Node* const worldNode = ParamNode(CacheScriptNode, 0x260))
			worldNode->GetWorldPos(world);

		{
			float dx = point.x - world.x;
			float dy = point.y - world.y;
			float dz = point.z - world.z;
			const float len2 = dx * dx + dy * dy + dz * dz;
			if (len2 > 0.0f)
			{
				const float invLen = 1.0f / sqrtf(len2);
				dx *= invLen;
				dy *= invLen;
				dz *= invLen;
			}
			else
			{
				dx = dy = dz = 0.0f;
			}
			node->SetPos(Vector4f(point.x - dx, point.y - dy, point.z - dz, 0.0f));
		}
		if (thread->HasCallStackRef())
			return;

		{
			Orientation worldOrient;
			if (Node* const worldNode = ParamNode(CacheScriptNode, 0x260))
				worldNode->GetWorldOrient((int*)&worldOrient);
			node->SetWorldOrient(worldOrient);
		}
		if (thread->HasCallStackRef())
			return;

		{
			Orientation orient;
			node->GetOrient(orient);
			const float angle = -0.5f * *(const float*)&args[3];
			const float cosA = Helper_4659A0(angle);
			const float sinA = Helper_465AA0(angle);
			Orientation out;
			out.w = orient.w * cosA - orient.x * sinA;
			out.x = orient.w * sinA + orient.x * cosA;
			out.y = orient.y * cosA + orient.z * sinA;
			out.z = -orient.y * sinA + orient.z * cosA;
			node->SetOrient(out);
		}

		{
			Node* const journalNode = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x5C);
			if (journalNode)
				journalNode->_86B4B0(1);
			Vector4f other;
			Node* const listNode = ParamNode(journalNode, 0x0C);
			Node* target = nullptr;
			if (listNode && listNode->m_Parameters)
			{
				const uint32_t* const row = *(const uint32_t* const*)((const char*)listNode + 0x04);
				(void)row;
				target = listNode;
			}
			//  Native walks listNode->[+4] twice to the indexed
			//  node; modelled with the raw list walk below.
			if (Node* const deep = DeepListNode_697710(listNode))
				deep->GetWorldPos(other);
			(void)target;
			const float dx = point.x - other.x;
			const float dy = point.y - other.y;
			const float dz = point.z - other.z;
			float scaled = (dx * dx + dy * dy + dz * dz) * 0.0004f;
			if (scaled < 0.0f)
				scaled = 0.0f;
			else if (scaled > 1.0f)
				scaled = 1.0f;
			ScriptThread::CurrentScriptNode = node;
			Local_6965C0(thread, &scaled);
		}
		if (thread->HasCallStackRef())
			return;

		{
			float value = *(const float*)&args[2];
			ScriptThread::CurrentScriptNode = node;
			Local_6964F0(thread, &value);
		}
		if (thread->HasCallStackRef())
			return;

		if (args[0] != 0)
		{
			float buf[3] = {0.3f, 0.0f, 0.05f};
			SendScript869E60(ParamNode(node, 0x0C), -4, buf);
		}
	}

	//  Purpose: 4-vector poll helper for Local_697710 (native poll
	//  @0x869E80 with a Vector4f out buffer at the same thunk).
	static void PollVec4_869E80(Node* node, const uint32_t propertyIndex, Vector4f& out)
	{
		out.x = out.y = out.z = out.a = 0.0f;
		if (node && node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
	}

	//  Purpose: deepest-node walk of Local_697710 (native raw loads
	//  [list+4] -> [+4] -> *elem -> *elem): returns the node whose
	//  world position is sampled, or nullptr when the chain breaks.
	static Node* DeepListNode_697710(Node* listNode)
	{
		if (!listNode)
			return nullptr;
		const uint32_t* const row = *(const uint32_t* const*)((const char*)listNode + 0x04);
		if (!row)
			return nullptr;
		const uint32_t* const elem = *(const uint32_t* const*)((const char*)row + 0x04);
		if (!elem)
			return nullptr;
		return (Node*)(uintptr_t)(*elem ? *(const uint32_t*)(uintptr_t)*elem : 0);
	}

	//  Purpose: state for method 0x4D3 (@0x6984D0): pack the four
	//  argument words into a stack temp and run Local_697710, then
	//  tail DecreaseStateMessageCount.
	static void State_6984D0(ScriptThread* thread, void* args)
	{
		uint32_t packed[4] = {0, 0, 0, 0};
		if (args)
		{
			const uint32_t* const in = (const uint32_t*)args;
			packed[0] = in[0];
			packed[1] = in[1];
			packed[2] = in[2];
			packed[3] = in[3];
		}
		Local_697710(thread, packed);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: unregistered placement helper @0x698180 (called by
	//  State_698480 with (thread, &args3) where args3 = {f0, f1,
	//  word2}): with v = args3[0] float, SetPos {0, v,0,0} on
	//  params+0x14, {0,-v,0,0} on +0x18, {v,0,0,0} on +0x1C and
	//  {0,-v,0,0} on +0x20 (same placement as Local_6964F0, inlined
	//  natively); _86A250(0x4F, &clamp(args3[1] * 0.0004f, 0, 1)) on
	//  params+0x10/+0x0C/+0x14/+0x18/+0x20/+0x1C in order (each
	//  gated); when args3[2] != 0: Helper_697460 with mode {3,
	//  args3[2]} (gated), Local_6966C0 on the current node (gated),
	//  and when args3[0] > 0 Helper_62E140 params+0x0C under Common;
	//  else: Local_6967A0 (gated), bail unless the Common
	//  params+0x84 -> +0x48 mode word equals 43, Helper_697460 with
	//  mode {0,0} (gated) and Helper_62E110 params+0x10 under Common.
	static void Local_698180(ScriptThread* thread, const uint32_t* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !args)
			return;
		uint32_t* const parameters = node->m_Parameters;
		const float value = *(const float*)&args[0];

		if (Node* const target = ParamNode(node, 0x14))
			target->SetPos(Vector4f(0.0f, value, 0.0f, 0.0f));
		if (Node* const target = ParamNode(node, 0x18))
			target->SetPos(Vector4f(0.0f, -value, 0.0f, 0.0f));
		if (Node* const target = ParamNode(node, 0x1C))
			target->SetPos(Vector4f(value, 0.0f, 0.0f, 0.0f));
		if (Node* const target = ParamNode(node, 0x20))
			target->SetPos(Vector4f(0.0f, -value, 0.0f, 0.0f));

		float scaled = *(const float*)&args[1] * 0.0004f;
		if (scaled < 0.0f)
			scaled = 0.0f;
		else if (scaled > 1.0f)
			scaled = 1.0f;
		const int offsets[6] = {0x10, 0x0C, 0x14, 0x18, 0x20, 0x1C};
		for (int i = 0; i < 6; ++i)
		{
			if (Node* const target = ParamNode(node, offsets[i]))
				target->_86A250(0x4F, &scaled);
			if (thread->HasCallStackRef())
				return;
		}

		ScriptThread::CurrentScriptNode = node;
		if (args[2] != 0)
		{
			int modeWords[2] = {3, (int)args[2]};
			Helper_697460(thread, modeWords);
			if (thread->HasCallStackRef())
				return;
			ScriptThread::CurrentScriptNode = node;
			Local_6966C0(thread, nullptr);
			if (thread->HasCallStackRef())
				return;
			if (value > 0.0f)
			{
				int word = (int)parameters[0x0C / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140(thread, &word);
			}
			return;
		}

		Local_6967A0(thread, nullptr);
		if (thread->HasCallStackRef())
			return;
		uint32_t commonModeWord = 0;
		if (CommonScriptNode && CommonScriptNode->m_Parameters)
		{
			Node* const holder = ParamNode(CommonScriptNode, 0x84);
			Node* const modeNode = ParamNode(holder, 0x48);
			if (modeNode && modeNode->m_Parameters)
				commonModeWord = modeNode->m_Parameters[0x6C / sizeof(uint32_t)];
		}
		if (commonModeWord != 0x2B)
			return;
		{
			int modeWords[2] = {0, 0};
			ScriptThread::CurrentScriptNode = node;
			Helper_697460(thread, modeWords);
		}
		if (thread->HasCallStackRef())
			return;
		{
			int word = (int)parameters[0x10 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, &word);
		}
	}

	//  Purpose: state for method 0x492 (@0x698480): pack {args[0]
	//  float, args[1] float, args[2] word} into a stack temp and run
	//  Local_698180, then tail DecreaseStateMessageCount.
	static void State_698480(ScriptThread* thread, void* args)
	{
		uint32_t packed[3] = {0, 0, 0};
		if (args)
		{
			const uint32_t* const in = (const uint32_t*)args;
			packed[0] = in[0];
			packed[1] = in[1];
			packed[2] = in[2];
		}
		Local_698180(thread, packed);
		thread->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("HUD_bracket_ctrl", "Node", false, true);
		inst->AddMember(0x10ce, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0xf5c, nullptr, 0);
		inst->AddMember(0x10cf, nullptr, 0);
		inst->AddMember(0x10d0, nullptr, 0);
		inst->AddMember(0x10d1, nullptr, 0);
		inst->AddMember(0x10d2, nullptr, 0);
		inst->AddMember(0x10d3, nullptr, 0);
		inst->SetField60(&Handler_696320);
		inst->AddMethod(0x13a, &Handler_696320, &State_697300);
		inst->AddMethod(0x48d, &Handler_6963E0, &State_697390);
		inst->AddMethod(0x492, &Handler_6963E0, &State_698480);
		inst->AddMethod(0x493, &Handler_6963E0, &State_696450);
		inst->AddMethod(0x494, &Handler_6963E0, &State_6973D0);
		inst->AddMethod(0x495, &Handler_696390, &State_697350);
		inst->AddMethod(0x4d1, &Handler_6963E0, &State_697400);
		inst->AddMethod(0x4d2, &Handler_6963E0, &State_697430);
		inst->AddMethod(0x4d3, &Handler_6963E0, &State_6984D0);
		inst->AddLocal(&Handler_696320, nullptr);
		inst->AddLocal(&Handler_696390, nullptr);
		inst->AddLocal(&Handler_6963E0, nullptr);
		inst->CalculateSize();
		return inst;
	};
};

HUD_bracket_ctrl::Create();
