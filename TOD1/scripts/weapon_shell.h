// weapon_shell script class. Native ctor @0x848DA0: Scriptbaked
// ctor 0x48A530 ("weapon_shell", "Model", 0, 1),
// field_60 = 0x843D10, 31 AddMember calls (native order),
// 15 AddMethod calls (push order state, thread, id) and
// 11 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0xd7: thread 0x844310, state 0x845840
//   method 0xd7: thread 0x845960, state 0x845FD0
//   method 0x13a: thread 0x843D10, state 0x8442C0
//   method 0x13b: thread 0x843D10, state 0x843E40
//   method 0x13c: thread 0x843D10, state 0x843D80
//   method 0x161: thread 0x843D10, state 0x843FB0
//   method 0x1d7: thread 0x844310, state 0x845240
//   method 0x4db: thread 0x844310, state 0x848AA0
//   method 0x4db: thread 0x845960, state 0x848C40
//   method 0x4e4: thread 0x843EB0, state 0x8486D0
//   method 0x4e5: thread 0x843EB0, state 0x848730
//   method 0x4e6: thread 0x843EB0, state 0x8489F0
//   method 0x4e7: thread 0x844310, state 0x845300
//   method 0x4e8: thread 0x844310, state 0x8454A0
//   method 0x4e9: thread 0x844310, state 0x8454C0
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x843D10.
class weapon_shell : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x843D10 when park-shaped,
	//  plus any byte-identical siblings): state 0 falls through,
	//  states 1/2 pop-wait via @48E8F0(2) (-1 pops the callstack,
	//  1 returns), any other state pops the callstack; park
	//  epilogue state=1, sleep flags, scene-time read, sleep-until
	//  -1 (HUD_menues Handler_6D8360 shape, same as
	//  Trigger_Root_Menu::ParkHandler).
	static void ParkHandler(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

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
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park field_60 and thread handler and local proc @0x843D10 (methods 0x13a, 0x13b, 0x13c, 0x161). Native body is the shared park shape; body in ParkHandler.
	static void Handler_843D10(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: park-variant thread handler @844310
	//  (thread handler for method(s) 0xD7/0x1D7/0x4DB/0x4E7-0x4E9, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 pops the callstack with no stack-size decrement, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_844310(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				if (result == -1)
				{					thread->PopFromCallstack();
					return;
				}
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: park-variant thread handler @845960
	//  (thread handler for method(s) 0xD7/0x4DB, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 7 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_845960(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
			}
			break;

		default:
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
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

	//  Purpose: park-variant thread handler @843EB0
	//  (thread handler for method(s) 0x4E4-0x4E6, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 pops the callstack with no stack-size decrement, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_843EB0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			break;

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				if (result == -1)
				{					thread->PopFromCallstack();
					return;
				}
			}
			break;

		default:
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: paired state for method 0xD7 (@845840, objdump):
	//  when the argument block's word1 equals Common params[0x84]
	//  and its leading float is positive, HasPropertyId
	//  (@0x86A130, Cache params[0xCC]) on args word2; when that hits,
	//  poll property 0 on it (@0x869E80) and accept value 8 or 0xE.
	//  On acceptance direct-send -7 to this node's params[0x18]
	//  (@0x869E60); with no saved callstack ref, trigger 0x4DB on
	//  this node with {1, zero vector} (@0x487F70/@0x86A340).
	//  Tail Decrease (@0x48CD50). The native arg block is
	//  {float, word, Node*}; null guards are port-side.
	static void State_845840(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && args)
		{
			const uint32_t* const argWords = (const uint32_t*)args;
			if (argWords[1] == ParamWord(CommonScriptNode, 0x84) &&
			    *(const float*)args > 0.0f)
			{
				Node* const target = (Node*)(uintptr_t)argWords[2];
				int ga[2] = {0, (int)ParamWord(CacheScriptNode, 0xcc)};
				if (target && (uintptr_t)target >= 0x1000000)
					target->HasPropertyId(ga);
				if (ga[0])
				{
					uint32_t poll = 0;
					PollWord_869E80(target, 0, poll);
					bool fire = (poll == 8);
					if (!fire)
					{
						PollWord_869E80(target, 0, poll);
						fire = (poll == 0xe);
					}
					if (fire)
					{
						SendScript869E60(ParamNode(node, 0x18), -7, nullptr);
						if (!thread->HasCallStackRef())
						{
							Vector4f zeroVec;
							if (tBuiltin)
								tBuiltin->GetZeroVector(zeroVec);
							uint32_t trigBuf[4] = {
								1,
								*(const uint32_t*)&zeroVec.x,
								*(const uint32_t*)&zeroVec.y,
								*(const uint32_t*)&zeroVec.z
							};
							node->TriggerGlobalScript(0x4db, trigBuf);
						}
					}
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (@845FD0, objdump):
	//  same argument gate as State_845840 (args word1 equals Common
	//  params[0x84], leading float positive). On match direct-send -7
	//  to this node's params[0x18] (@0x869E60); with no saved
	//  callstack ref, trigger 0x4DB on this node with
	//  {1, params[0x18] node params[0x4C], zero vector}
	//  (@0x86A340; the zero vector is the [0x9B7084] constant).
	//  Tail Decrease (@0x48CD50).
	static void State_845FD0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && args)
		{
			const uint32_t* const argWords = (const uint32_t*)args;
			if (argWords[1] == ParamWord(CommonScriptNode, 0x84) &&
			    *(const float*)args > 0.0f)
			{
				SendScript869E60(ParamNode(node, 0x18), -7, nullptr);
				if (!thread->HasCallStackRef())
				{
					uint32_t trigBuf[5] = {
						1,
						ParamWord(ParamNode(node, 0x18), 0x4c),
						0, 0, 0
					};
					node->TriggerGlobalScript(0x4db, trigBuf);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@8442C0, objdump):
	//  calls the 0x844020 init helper (Helper_844020) and, when its
	//  *out flag comes back zero, journals 3 on this node and clears
	//  params+0x14. Tail Decrease (@0x48CD50). The native *out local
	//  is seeded from the entry ecx (undefined); the port starts at 0.
	static void State_8442C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		uint32_t out = 0;
		Helper_844020(thread, &out);
		if (out == 0 && node && params)
		{
			node->_86B4B0(3);
			params[0x14 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@843E40,
	//  objdump): triggers global script 0x4E1 (@0x86A340, null args) on this node, direct-sends (@0x869E60), Get/SetUserType bit ops (@0x48F390/@0x48F3A0); tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_843E40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			Trig86A340(node, 0x4E1, nullptr);
			SendScript869E60(node, 0, nullptr);
			node->SetUserType(node->GetUserType());
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@843D80,
	//  objdump): clears params words through ClearNodePairIfTaggedForUnload (@0x629490) under CommonScriptNode with journals (0x1C, 0x1D and predecessors) then triggers global script 0x4E1 (@0x86A340), direct-sends (@0x869E60), Get/SetUserType bit ops (@0x48F390/@0x48F3A0); tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_843D80(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			auto clearStep = [&](int off, int journal)
			{
				uint32_t pair[2] = {0, params[off / sizeof(uint32_t)]};
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
				node->_86B4B0((uint32_t)journal);
				params[off / sizeof(uint32_t)] = pair[0];
			};
			clearStep(0x28, 0x1B);
			clearStep(0x2C, 0x1C);
			clearStep(0x30, 0x1D);
			Trig86A340(node, 0x4E1, nullptr);
			SendScript869E60(node, 0, nullptr);
			node->SetUserType(node->GetUserType());
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x843FB0,
	//  objdump): direct-sends (@0x869E60, null args) to
	//  the node+0x40 -> params+0x48 node (script from the
	//  native call), stores method information pairing
	//  Handler_843D10 -> Handler_843EB0 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_843FB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node40 = node
			? (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40)
			: nullptr;
		SendScript869E60(
			node40 ? (Node*)(uintptr_t)ParamWord(node40, 0x48) : nullptr,
			0, nullptr);
		thread->StoreMethodInformation(&Handler_843D10, 0, &Handler_843EB0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@845240, objdump):
	//  bail to the tail while thread local slot0 ([0xA3B760]
	//  CurrentLocalOffset) is non-zero. Otherwise poll property 0xC
	//  (@0x869E80) on the Cache params[0x264] node's params[0x10]
	//  node, TriggerScript(0x4F, 0x102, {1.0f}) (@0x86A2B0) on the
	//  polled node, and with no saved callstack ref poll again,
	//  install CommonScriptNode as current and run the 0x62E140
	//  flag helper on the polled word. Tail Decrease (@0x48CD50).
	static void State_845240(ScriptThread* thread, void*)
	{
		if (thread->CurrentLocalSlot(0) != 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
		uint32_t poll = 0;
		PollWord_869E80(target, 0xc, poll);
		Node* const polled = (Node*)(uintptr_t)poll;
		if (polled)
		{
			//  Native writes only the leading float of the argument
			//  block; the remaining words are stack garbage.
			float vec[4] = {1.0f, 0.0f, 0.0f, 0.0f};
			polled->TriggerScript(0x4f, 0x102, (const uint8_t*)vec);
		}

		if (!thread->HasCallStackRef())
		{
			PollWord_869E80(target, 0xc, poll);
			int slot = (int)poll;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: matrix-to-quaternion conversion (@0x46BB10, trace/diagonal
	//  branch selection; character_Normal_Move_ctrl copy). Input is a 4x4
	//  row-major matrix, output the quaternion (x,y,z,w) in out4.
	static void Helper_46BB10(const float* m, float* out4)
	{
		const float trace = m[0] + m[5] + m[10];
		if (trace > 0.0f)
		{
			const float s = sqrtf(trace + 1.0f) * 2.0f;
			out4[3] = 0.25f * s;
			out4[0] = (m[9] - m[6]) / s;
			out4[1] = (m[2] - m[8]) / s;
			out4[2] = (m[7] - m[1]) / s;
		}
		else if (m[0] > m[5] && m[0] > m[10])
		{
			const float s = sqrtf(1.0f + m[0] - m[5] - m[10]) * 2.0f;
			out4[3] = (m[9] - m[6]) / s;
			out4[0] = 0.25f * s;
			out4[1] = (m[1] + m[4]) / s;
			out4[2] = (m[2] + m[8]) / s;
		}
		else if (m[5] > m[10])
		{
			const float s = sqrtf(1.0f + m[5] - m[0] - m[10]) * 2.0f;
			out4[3] = (m[2] - m[8]) / s;
			out4[0] = (m[1] + m[4]) / s;
			out4[1] = 0.25f * s;
			out4[2] = (m[6] + m[9]) / s;
		}
		else
		{
			const float s = sqrtf(1.0f + m[10] - m[0] - m[5]) * 2.0f;
			out4[3] = (m[7] - m[1]) / s;
			out4[0] = (m[2] + m[8]) / s;
			out4[1] = (m[6] + m[9]) / s;
			out4[2] = 0.25f * s;
		}
	}

	//  Purpose: native helper @0x62A150 (cdecl (thread, buf)): builds an
	//  orthonormal rotation basis from buf[4..6] (secondary axis Y when the
	//  XZ length is >= 0.9f, else Z) and writes its quaternion to buf[0..3]
	//  (vehicle_placeholder copy).
	static void Helper_62A150(ScriptThread*, uint32_t* buf)
	{
		if (!buf)
			return;
		float* const out = (float*)buf;
		const float x = out[4], y = out[5], z = out[6];
		float f2 = -x;
		const float f4 = z;
		float f5 = 0.0f;
		if (0.9f <= f2 * f2 + f4 * f4) //  @0x9B38F0
			f2 = 1.0f;
		else
		{
			f5 = 1.0f;
			f2 = 0.0f;
		}
		float m[16] = {};
		m[0] = z * f2;
		m[1] = 0.0f - z * f5;
		m[2] = y * f5 - f2 * x;
		m[5] = 1.0f;
		m[8] = x;
		m[9] = y;
		m[10] = z;
		float q[4];
		Helper_46BB10(m, q);
		out[0] = q[0];
		out[1] = q[1];
		out[2] = q[2];
		out[3] = q[3];
	}

	//  Purpose: native @0x8460B0 (cdecl (thread, buf)): weapon-shell world
	//  placement. Snapshots the current node's world position and the
	//  Common 0x84 node's world orientation, fires 0xE6 with params+0x70,
	//  then resolves the 0x18 node's 0x58 chain and dispatches 0xF6 with
	//  position/orientation (or a target-derived quaternion built by
	//  Helper_62A150). buf = {result, mode, target x, y, z}.
	static void Helper_8460B0(ScriptThread* thread, uint32_t* buf)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !buf)
			return;
		uint32_t* const params = node->m_Parameters;

		auto bits = [](const float f) { uint32_t w; std::memcpy(&w, &f, 4); return w; };
		//  Element walk of GlobalScriptsArray[65] lists (raw layout).
		auto listElem = [](Node* listNode, int index) -> Node*
		{
			DataType* const type = (DataType*)GlobalScriptsArray[65];
			if (!listNode || !type)
				return nullptr;
			const uint32_t holder = *(const uint32_t*)(uintptr_t)((uintptr_t)listNode + 4);
			if (!holder)
				return nullptr;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(holder + 4);
			if (!base)
				return nullptr;
			const int32_t scale = *(const int32_t*)((const char*)type + 0x24);
			return (Node*)(uintptr_t)*(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};
		auto cacheElem = [&]() -> Node*
		{
			return listElem((CacheScriptNode && CacheScriptNode->m_Parameters)
				? (Node*)(uintptr_t)CacheScriptNode->m_Parameters[0x3f0 / sizeof(uint32_t)] : nullptr, 0x2c);
		};

		Vector4f worldPos;
		node->GetWorldPos(worldPos);
		if (thread->HasCallStackRef())
			return;

		int orient[4] = { 0, 0, 0, 0 };
		if (Node* const orientNode = ParamNode(CommonScriptNode, 0x84))
			orientNode->GetWorldOrient(orient);
		if (thread->HasCallStackRef())
			return;

		if (params[0x80 / sizeof(uint32_t)] != 0)
		{
			uint32_t scriptArg = params[0x58 / sizeof(uint32_t)];
			node->TriggerScript(0x49, 0xfb, (const uint8_t*)&scriptArg);
			if (thread->HasCallStackRef())
				return;
		}

		Node* const p18 = (Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)];
		{
			Node* const e6Node = (p18 && p18->m_Parameters)
				? (Node*)(uintptr_t)p18->m_Parameters[0xc / sizeof(uint32_t)] : nullptr;
			uint32_t e6Args[2] = { params[0x70 / sizeof(uint32_t)], 0xffffffffu };
			if (e6Node)
				e6Node->TriggerGlobalScript(0xe6, e6Args);
		}
		if (thread->HasCallStackRef())
			return;

		Node* const n58 = (p18 && p18->m_Parameters)
			? (Node*)(uintptr_t)p18->m_Parameters[0x58 / sizeof(uint32_t)] : nullptr;
		uint32_t pos[3] = { bits(worldPos.x), bits(worldPos.y), bits(worldPos.z) };
		uint32_t ori[4] = { (uint32_t)orient[0], (uint32_t)orient[1],
		                    (uint32_t)orient[2], (uint32_t)orient[3] };
		uint32_t args7[7] = { 0, 0, 0, 0, 0, 0, 0 };
		auto fillPosOri = [&]()
		{
			args7[0] = pos[0]; args7[1] = pos[1]; args7[2] = pos[2];
			args7[3] = ori[0]; args7[4] = ori[1]; args7[5] = ori[2]; args7[6] = ori[3];
		};

		if (params[0x78 / sizeof(uint32_t)] == 0)
		{
			if (buf[1] == 0) { buf[0] = 0; return; }
		}
		else if (buf[1] == 0)
		{
			if (params[0xc / sizeof(uint32_t)] == 4)
			{
				if (n58) n58->_86B4B0(0x12);
				if (n58 && *(const uint32_t*)(uintptr_t)n58 == 0)
				{
					fillPosOri();
					if (n58) n58->_86B4B0(0xdc);
					if (n58) n58->TriggerGlobalScript(0xf6, args7);
					if (thread->HasCallStackRef()) return;
					if (n58) n58->_86B4B0(0xdc);
					if (n58) n58->TriggerGlobalScript(0xf6, args7);
					if (!thread->HasCallStackRef()) buf[0] = 1;
					return;
				}
				if (CacheScriptNode) CacheScriptNode->_86B4B0(0xdc);
				if (Node* const elem = cacheElem())
				{
					fillPosOri();
					elem->TriggerGlobalScript(0xf6, args7);
				}
				if (thread->HasCallStackRef()) return;
			}

			if (buf[2] == 0 && buf[3] == 0 && buf[4] == 0)
			{
				fillPosOri();
				if (n58) n58->TriggerGlobalScript(0xf6, args7);
				if (!thread->HasCallStackRef()) buf[0] = 1;
				return;
			}

			uint32_t helperBuf[8] = { 0, 0, 0, 0, buf[2], buf[3], buf[4], 0 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62A150(thread, helperBuf);
			args7[0] = pos[0]; args7[1] = pos[1]; args7[2] = pos[2];
			args7[3] = helperBuf[0]; args7[4] = helperBuf[1];
			args7[5] = helperBuf[2]; args7[6] = helperBuf[3];
			if (n58) n58->TriggerGlobalScript(0xf6, args7);
			if (!thread->HasCallStackRef()) buf[0] = 1;
			return;
		}

		//  Target already set: refresh the 0x3F0 chain or send -5.
		if (params[0xc / sizeof(uint32_t)] == 4)
		{
			if (CacheScriptNode) CacheScriptNode->_86B4B0(0xdc);
			if (Node* const elem = cacheElem())
			{
				fillPosOri();
				elem->TriggerGlobalScript(0xf6, args7);
			}
			if (!thread->HasCallStackRef()) buf[0] = 0;
			return;
		}
		uint32_t sendArg = 1;
		SendScript869E60(p18, -5, &sendArg);
		if (!thread->HasCallStackRef()) buf[0] = 1;
	}

	//  Purpose: native @0x846580 (cdecl (thread, unused); real body
	//  0x846580-0x847F10): weapon-shell aim/target sweep, run by
	//  State_848AA0/State_848C40 after Helper_8460B0 reports a target.
	//  It reads the current node's mode (params+0x0C), journals 0xCF on
	//  Cache and takes the mode's aim word (property 0x111F) from one
	//  Cache+0x3BC list element (mode 0/1/2/3/4/5-7 -> element
	//  13/12/11/19/18/17), plus a radius float (params
	//  0x14/0x13/0x0C/0x0E/0x10/0x12) and a 0/1 flag. Mode 4 also sends
	//  -6 {params+0x24, params+0x78, world pos, 6.0f} to Cache
	//  params+0x254. It then quadtree-queries (radius = the mode float,
	//  mask 0x40) around the current node and, per element carrying
	//  Cache params+0xE8, builds a jittered element-minus-current
	//  offset, scales it by a distance falloff and Cache+0x458 element
	//  1's property 0x191, and (for elements carrying Cache params+0xCC)
	//  fires global script 0xD7 on the element with an 11-word packet
	//  {aim word, params+0x24, current node, element/property 0x69D,
	//  dir.xyz, pos.xyz, flag}. A second radius-2 query sends 0x4E0 to
	//  elements whose property-5 target is not {0x17, 0x13}, then
	//  reconciles flags along a Cache params+0x24 property chain.
	//  Receivers are the ecx values at each call site (objdump).
	static void Helper_846580(ScriptThread* thread)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters || !thread)
			return;
		uint32_t* const params = cur->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto bits = [](float f) { uint32_t w; std::memcpy(&w, &f, 4); return w; };
		auto asFloat = [](uint32_t w) { float f; std::memcpy(&f, &w, 4); return f; };
		auto listCount = [](uint32_t list) {
			return list ? (int)(*(const uint32_t*)(uintptr_t)(list + 8)) : 0; };
		auto elemSize = [&]() { return ListElemSize(list65); };
		auto listElem = [&](uint32_t list, int index) {
			return ElemAt(list, index, list65); };
		auto poll = [](Node* node, uint32_t id) -> uint32_t {
			uint32_t v = 0; PollWord_869E80(node, id, v); return v; };
		auto normalize3 = [](float& x, float& y, float& z) {
			const float len2 = x * x + y * y + z * z;
			if (len2 != 0.0f)
			{
				const float inv = 1.0f / sqrtf(len2);
				x *= inv; y *= inv; z *= inv;
			} };

		uint32_t list = 0;
		if (list65)
			list65->ReturnNew(&list);
		auto bail = [&]() { if (list65) list65->Delete((char*)&list); };

		uint32_t aimWord = 0;      //  local_408
		float modeRadius = 0.0f;   //  local_404
		uint32_t modeFlag = 0;    //  local_400

		auto cacheMark = [](uint32_t id) {
			if (CacheScriptNode) CacheScriptNode->_86B4B0(id); };
		auto cacheAimWord = [&](int index) -> uint32_t
		{
			uint32_t value = 0;
			Node* const elem = listElem(ParamWord(CacheScriptNode, 0x3bc), index);
			if (elem)
				elem->GetScriptEntityPropertyValue(0x111f, (uint8_t*)&value);
			return value;
		};

		const uint32_t mode = params[0xC / sizeof(uint32_t)];
		switch (mode)
		{
		case 0:
			cacheMark(0xcf);
			aimWord = cacheAimWord(13);
			modeRadius = asFloat(params[0x14 / sizeof(uint32_t)]);
			modeFlag = 1;
			break;

		case 1:
			cacheMark(0xcf);
			aimWord = cacheAimWord(12);
			modeRadius = asFloat(params[0x13 / sizeof(uint32_t)]);
			modeFlag = 1;
			break;

		case 2:
			cacheMark(0xcf);
			aimWord = cacheAimWord(11);
			modeRadius = asFloat(params[0x0C / sizeof(uint32_t)]);
			modeFlag = 1;
			break;

		case 3:
			cacheMark(0xcf);
			aimWord = cacheAimWord(19);
			modeRadius = asFloat(params[0x0E / sizeof(uint32_t)]);
			modeFlag = 1;
			break;

		case 4:
			cacheMark(0xcf);
			aimWord = cacheAimWord(18);
			modeRadius = asFloat(params[0x10 / sizeof(uint32_t)]);
			modeFlag = 0;
			{
				Node* const n58 = (Node*)(uintptr_t)ParamWord(ParamNode(cur, 0x18), 0x58);
				if (n58)
					n58->_86B4B0(0x12);
				if (n58 && *(const uint32_t*)(uintptr_t)n58 != 0)
				{
					Node* const sendNode = ParamNode(CacheScriptNode, 0x254);
					uint32_t sendArgs[6];
					sendArgs[0] = params[0x24 / sizeof(uint32_t)];
					sendArgs[1] = params[0x78 / sizeof(uint32_t)];
					Vector4f pos;
					cur->GetWorldPos(pos);
					sendArgs[2] = bits(pos.x);
					sendArgs[3] = bits(pos.y);
					sendArgs[4] = bits(pos.z);
					sendArgs[5] = bits(6.0f);
					SendScript869E60(sendNode, -6, sendArgs);
					if (thread->HasCallStackRef()) { bail(); return; }
				}
			}
			break;

		default:
			{
				if (mode != 6 && mode != 7 && mode != 5)
					break;
				cacheMark(0xcf);
				aimWord = cacheAimWord(17);
				modeRadius = asFloat(params[0x12 / sizeof(uint32_t)]);
				modeFlag = 1;

				Node* const listNode = ParamNode(cur, 0x18);
				uint32_t listWord = ParamWord(listNode, 0x18);
				if (listNode)
					listNode->_86B4B0(4);
				int index = 0;
				int count = listCount(listWord) / elemSize();
				while (index < count)
				{
					Node* const elem = listElem(listWord, index);
					if (elem)
					{
						uint32_t flag = 0;
						PollWord_869E80(elem, 0, flag);
						if (flag == 0)
						{
							uint32_t prop = 0;
							elem->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop);
							if (Node* const propNode = (Node*)(uintptr_t)prop)
								propNode->TriggerGlobalScript(0x4df, nullptr);
							if (thread->HasCallStackRef()) { bail(); return; }
						}
					}
					listWord = ParamWord(listNode, 0x18);
					if (listNode)
						listNode->_86B4B0(4);
					++index;
					count = listCount(listWord) / elemSize();
				}
				{
					uint32_t op = ParamWord(listNode, 0x18);
					if (listNode)
						listNode->_86B4B0(4);
					if (list65)
						list65->PerformOperation(3, &op);
				}
			}
			break;
		}

		//  Query 1: radius = the mode float, mask 0x40, truth 1.
		{
			int query[7] = { 0, 0, 0, 0, 0, 0, 0 };
			Vector4f pos;
			cur->GetWorldPos(pos);
			query[1] = (int)bits(pos.x);
			query[2] = (int)bits(pos.y);
			query[3] = (int)bits(pos.z);
			query[4] = (int)bits(modeRadius);
			query[5] = 0x40;
			query[6] = 1;
			if (tBuiltin)
				tBuiltin->QuadTreeQuery(query);
			if (list65)
				list65->Delete((char*)&list);
			list = (uint32_t)query[0];
		}
		if (thread->HasCallStackRef()) { bail(); return; }

		const int count1 = listCount(list) / elemSize();
		for (int i = 0; i < count1; ++i)
		{
			Node* const elem = listElem(list, i);

			//  Element-minus-current offset, source = element or its
			//  property-0x69F node when it carries Cache params+0xE8.
			float dx = 0.0f, dy = 0.0f, dz = 0.0f;
			{
				int hp[2] = { 0, (int)ParamWord(CacheScriptNode, 0xe8) };
				if (elem)
					elem->HasPropertyId(hp);
				Node* src = elem;
				if (hp[0] != 0)
				{
					uint32_t srcWord = 0;
					if (elem)
						elem->GetScriptEntityPropertyValue(0x69f, (uint8_t*)&srcWord);
					src = (Node*)(uintptr_t)srcWord;
				}
				Vector4f srcPos;
				Vector4f curPos;
				if (src) src->GetWorldPos(srcPos);
				cur->GetWorldPos(curPos);
				dx = srcPos.x - curPos.x;
				dy = srcPos.y - curPos.y;
				dz = srcPos.z - curPos.z;
			}
			if (thread->HasCallStackRef()) { bail(); return; }

			//  Jitter the offset (Rand_number @0x484FA0) and derive the
			//  contact scale from its length.
			float rand1 = 0.0f, rand2 = 0.0f;
			if (tBuiltin)
			{
				tBuiltin->Rand_number(&rand1);
				tBuiltin->Rand_number(&rand2);
			}
			dx += (rand1 - 0.5f) * 2.0f;
			dy += 3.5f;
			dz += (rand2 - 0.5f) * 2.0f;
			const float len = sqrtf(dx * dx + dy * dy + dz * dz);
			const float contactScale =
				(asFloat(modeFlag) * 0.05f) * ((modeRadius - len) * 0.05f) + 15.0f;

			//  Element 1 of Cache params+0x458 carries the aim scale.
			cacheMark(0xf6);
			float aimScale = 0.0f;
			{
				uint32_t v = 0;
				Node* const e1 = listElem(ParamWord(CacheScriptNode, 0x458), 1);
				if (e1)
					e1->GetScriptEntityPropertyValue(0x191, (uint8_t*)&v);
				aimScale = asFloat(v);
			}

			float dirx = dx, diry = dy, dirz = dz;
			normalize3(dirx, diry, dirz);
			const float scale = aimScale * contactScale;
			dirx *= scale;
			diry *= scale;
			dirz *= scale;
			normalize3(dirx, diry, dirz);

			//  Packet gate: the element must carry Cache params+0xCC.
			int hp[2] = { 0, (int)ParamWord(CacheScriptNode, 0xcc) };
			if (elem)
				elem->HasPropertyId(hp);
			if (hp[0] == 0)
				continue;

			uint32_t packet[11] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
			uint32_t kind = poll(elem, 0);
			if (kind == 6)
			{
				packet[0] = aimWord;
				packet[1] = params[0x24 / sizeof(uint32_t)];
				packet[2] = (uint32_t)(uintptr_t)cur;
				packet[3] = (uint32_t)(uintptr_t)elem;
				packet[4] = bits(dirx);
				packet[5] = bits(diry);
				packet[6] = bits(dirz);
				Vector4f pos;
				if (elem) elem->GetWorldPos(pos);
				packet[7] = bits(pos.x);
				packet[8] = bits(pos.y);
				packet[9] = bits(pos.z);
				packet[10] = modeFlag;
			}
			else
			{
				uint32_t kind2 = poll(elem, 0);
				if (kind2 == 0 || poll(elem, 0) == 0x13)
				{
					uint32_t p698 = 0;
					uint32_t p69d = 0;
					if (elem)
						elem->GetScriptEntityPropertyValue(0x698, (uint8_t*)&p698);
					if (Node* const n698 = (Node*)(uintptr_t)p698)
						n698->GetScriptEntityPropertyValue(0x69d, (uint8_t*)&p69d);
					packet[0] = aimWord;
					packet[1] = params[0x24 / sizeof(uint32_t)];
					packet[2] = (uint32_t)(uintptr_t)cur;
					packet[3] = p69d;
					packet[4] = bits(dirx);
					packet[5] = bits(diry);
					packet[6] = bits(dirz);
					Vector4f pos;
					if (elem) elem->GetWorldPos(pos);
					packet[7] = bits(pos.x - dirx * 0.3f);
					packet[8] = bits(pos.y - diry * 0.3f);
					packet[9] = bits(pos.z - dirz * 0.3f);
					packet[10] = modeFlag;
				}
				else
				{
					packet[0] = aimWord;
					packet[1] = params[0x24 / sizeof(uint32_t)];
					packet[2] = (uint32_t)(uintptr_t)cur;
					packet[3] = (uint32_t)(uintptr_t)elem;
					packet[4] = bits(dirx);
					packet[5] = bits(diry);
					packet[6] = bits(dirz);
					Vector4f pos;
					if (elem) elem->GetWorldPos(pos);
					packet[7] = bits(pos.x);
					packet[8] = bits(pos.y);
					packet[9] = bits(pos.z);
					packet[10] = modeFlag;
				}
			}
			if (elem)
				elem->TriggerGlobalScript(0xd7, packet);
			if (thread->HasCallStackRef()) { bail(); return; }
		}

		//  Query 2: radius 2.0, mask 1, truth 1.
		{
			int query[7] = { 0, 0, 0, 0, 0, 0, 0 };
			Vector4f pos;
			cur->GetWorldPos(pos);
			query[1] = (int)bits(pos.x);
			query[2] = (int)bits(pos.y);
			query[3] = (int)bits(pos.z);
			query[4] = (int)bits(2.0f);
			query[5] = 1;
			query[6] = 1;
			if (tBuiltin)
				tBuiltin->QuadTreeQuery(query);
			if (list65)
				list65->Delete((char*)&list);
			list = (uint32_t)query[0];
		}
		if (thread->HasCallStackRef()) { bail(); return; }

		{
			const int count2 = listCount(list) / elemSize();
			for (int i = 0; i < count2; ++i)
			{
				Node* const elem = listElem(list, i);
				uint32_t p285 = 0;
				uint32_t p286 = 0;
				if (Node* const n5 = (Node*)(uintptr_t)poll(elem, 5))
					n5->GetScriptEntityPropertyValue(0x285, (uint8_t*)&p285);
				if (Node* const n5 = (Node*)(uintptr_t)poll(elem, 5))
					n5->GetScriptEntityPropertyValue(0x286, (uint8_t*)&p286);
				if (p285 != 0x17 || p286 != 0x13)
				{
					if (elem)
						elem->TriggerGlobalScript(0x4e0, nullptr);
					if (thread->HasCallStackRef()) { bail(); return; }
				}
			}
		}

		{
			Node* const A = ParamNode(cur, 0x24);
			Node* T = (Node*)(uintptr_t)poll(A, 0x17);
			Node* U = (Node*)(uintptr_t)poll(T, 5);
			if (U)
			{
				T = (Node*)(uintptr_t)poll(A, 0x17);
				U = (Node*)(uintptr_t)poll(T, 5);
				const int W = (int)poll(U, 1);
				if (W >= 0)
				{
					T = (Node*)(uintptr_t)poll(A, 0x17);
					Node* const X = (Node*)(uintptr_t)poll(T, 2);
					if (X)
						X->_86B4B0(2);
					T = (Node*)(uintptr_t)poll(A, 0x17);
					U = (Node*)(uintptr_t)poll(T, 5);
					const int Y = (int)poll(U, 1);
					if ((int32_t)(uintptr_t)ElemAt(ParamWord(X, 0x10), Y,
					                              (DataType*)GlobalScriptsArray[216]) > 0)
					{
						T = (Node*)(uintptr_t)poll(A, 0x17);
						U = (Node*)(uintptr_t)poll(T, 5);
						if (U && (((U->m_Flags.m_Flags & 0xFFF) >> 2) & 1) != 0)
						{
							T = (Node*)(uintptr_t)poll(A, 0x17);
							U = (Node*)(uintptr_t)poll(T, 5);
							Node* const V = (Node*)(uintptr_t)poll(A, 0x17);
							T = (Node*)(uintptr_t)poll(V, 5);
							U->SetFlags((int)((T ? (T->m_Flags.m_Flags & 0xFFF) : 0) - 4));
						}
					}
				}
			}
		}
		bail();
	}

	//  Purpose: paired state for method 0x4DB (@848AA0, objdump):
	//  clears UserType bit 0x40, sends -0x11/-0x13 on the Common
	//  params+0x84/params+0x64 node when its params+0x0C matches this
	//  node's params+0x20/params+0x18 word, removes this node from the
	//  ignore list of params+0x18/params+0x18/params+0x14, sets node flag
	//  bit 2 when clear, then (when the argument block's word 0 is set)
	//  runs Helper_8460B0 into thread local slot 3 with {mode = args[1],
	//  target = args[2..4]} and, on a nonzero result, re-runs
	//  Helper_846580. Journals 8 on this node, clears params+0x28 and
	//  re-arms Handler_844310 -> Handler_843EB0 (phase -1,
	//  GlobalScriptsArray[24]). Tail Decrease (@0x48CD50).
	static void State_848AA0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		node->SetUserType(node->GetUserType() & ~0x40);

		Node* const commonNode = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x64);
		if (ParamWord(commonNode, 0x0C) == ParamWord(ParamNode(node, 0x20), 0x18))
		{
			SendScript869E60(commonNode, -0x11, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			SendScript869E60(commonNode, -0x13, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		if (Node* const ignoreNode = ParamNode(ParamNode(ParamNode(node, 0x18), 0x18), 0x14))
		{
			int ignoreArg[1] = { (int)(uintptr_t)node };
			ignoreNode->RemoveIgnoreNode(ignoreArg);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		uint32_t bit2 = 0;
		{
			const uint32_t flags = node->m_Flags.m_Flags & 0xFFF;
			bit2 = (flags >> 2) & 1;
			if (bit2 == 0)
				node->SetFlags((int)(flags + 4));
		}

		if (args)
		{
			const uint32_t* const argWords = (const uint32_t*)args;
			if (argWords[0] != 0)
			{
				uint32_t buf[5] = {
					bit2, argWords[1], argWords[2], argWords[3], argWords[4]
				};
				ScriptThread::CurrentScriptNode = node;
				Helper_8460B0(thread, buf);
				thread->CurrentLocalSlot(3) = (int)buf[0];
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (buf[0] != 0)
				{
					ScriptThread::CurrentScriptNode = node;
					Helper_846580(thread);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}
		}

		node->_86B4B0(8);
		if (params)
			params[0x28 / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_844310, -1, &Handler_843EB0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[24]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DB (@848C40, objdump): the
	//  same UserType/Common-send/flag-2 prologue as State_848AA0, then
	//  (when the argument block's word 0 is set) Helper_8460B0 into
	//  thread local slot 6 with {mode = args[1], target = args[2..4]}
	//  and, on a nonzero result, Helper_846580. Re-arms Handler_845960 ->
	//  Handler_843EB0 (phase -1, GlobalScriptsArray[24]) and ends with
	//  the Decrease tail (@0x48CD50). No ignore-list or params+0x28
	//  work in this variant.
	static void State_848C40(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node)
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->SetUserType(node->GetUserType() & ~0x40);

		Node* const commonNode = ParamNode(ParamNode(CommonScriptNode, 0x84), 0x64);
		if (ParamWord(commonNode, 0x0C) == ParamWord(ParamNode(node, 0x20), 0x18))
		{
			SendScript869E60(commonNode, -0x11, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
			SendScript869E60(commonNode, -0x13, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		uint32_t bit2 = 0;
		{
			const uint32_t flags = node->m_Flags.m_Flags & 0xFFF;
			bit2 = (flags >> 2) & 1;
			if (bit2 == 0)
				node->SetFlags((int)(flags + 4));
		}

		if (args)
		{
			const uint32_t* const argWords = (const uint32_t*)args;
			if (argWords[0] != 0)
			{
				uint32_t buf[5] = {
					bit2, argWords[1], argWords[2], argWords[3], argWords[4]
				};
				ScriptThread::CurrentScriptNode = node;
				Helper_8460B0(thread, buf);
				thread->CurrentLocalSlot(6) = (int)buf[0];
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				if (buf[0] != 0)
				{
					ScriptThread::CurrentScriptNode = node;
					Helper_846580(thread);
					if (thread->HasCallStackRef())
					{
						thread->DecreaseStateMessageCount();
						return;
					}
				}
			}
		}

		thread->StoreMethodInformation(&Handler_845960, -1, &Handler_843EB0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[24]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: native @0x847F20 (helper of State_8486D0, method
	//  0x4E4): switch on the current node's params+0x0C (mode 0..7).
	//  It first forwards params+0x54 / +0x58 through TriggerScript
	//  (0x48/0xFA and 0x49/0xFB) when params+0x7C / +0x80 are set,
	//  then triggers global script 0x67 on params+0x18's node's
	//  params+0x0C. Per mode it fires global script 0x46 with one
	//  element of the Cache params+0x434 list(entity) and mirrors
	//  elements of the Cache params+0x410 / +0x3F0 lists into the
	//  current node's params 0x70..0x80. The Cache-side markers are
	//  journalled on CacheScriptNode, the property markers on the
	//  current node (objdump receivers).
	static void Helper_847F20(ScriptThread* thread)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters)
			return;
		uint32_t* const params = cur->m_Parameters;
		auto saved = [&]() { return thread && thread->HasCallStackRef(); };
		auto cacheWord = [](int off) { return ParamWord(CacheScriptNode, off); };
		auto cacheMark = [](uint32_t id) { if (CacheScriptNode) CacheScriptNode->_86B4B0(id); };
		auto curMark = [&](uint32_t id) { cur->_86B4B0(id); };
		//  Element walk of GlobalScriptsArray[65] lists (raw layout,
		//  Helper_8460B0 precedent).
		auto listElem = [](uint32_t listWord, int index) -> uint32_t
		{
			DataType* const type = (DataType*)GlobalScriptsArray[65];
			if (!listWord || !type)
				return 0;
			const uint32_t holder = *(const uint32_t*)(uintptr_t)((uintptr_t)listWord + 4);
			if (!holder)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(holder + 4);
			if (!base)
				return 0;
			const int32_t scale = *(const int32_t*)((const char*)type + 0x24);
			return *(const uint32_t*)(uintptr_t)(base + (uint32_t)(scale * index) * 4);
		};
		auto trigger = [&](int index)
		{
			uint32_t e = listElem(cacheWord(0x434), index);
			cur->TriggerGlobalScript(0x46, &e);
		};

		if (params[0x7C / 4] != 0)
		{
			uint32_t arg = params[0x54 / 4];
			((Node*)(uintptr_t)params[0x7C / 4])->TriggerScript(0x48, 0xFA, (const uint8_t*)&arg);
			if (saved())
				return;
		}
		if (params[0x80 / 4] != 0)
		{
			uint32_t arg = params[0x58 / 4];
			((Node*)(uintptr_t)params[0x80 / 4])->TriggerScript(0x49, 0xFB, (const uint8_t*)&arg);
			if (saved())
				return;
		}
		{
			Node* const n = ParamNode(cur, 0x18);
			Node* const target = (n && n->m_Parameters)
				? (Node*)(uintptr_t)n->m_Parameters[0xC / 4] : nullptr;
			if (target)
				target->TriggerGlobalScript(0x67, nullptr);
			if (saved())
				return;
		}

		const int mode = (int)params[0xC / 4];
		switch (mode)
		{
		case 0:
			cacheMark(0xED);
			trigger(7);
			if (saved()) return;
			{
				const uint32_t l = cacheWord(0x410);
				cacheMark(0xE4); curMark(0x1A);
				params[0x70 / 4] = listElem(l, 1);
			}
			{
				const uint32_t l = cacheWord(0x3F0);
				cacheMark(0xDC); curMark(0x1C);
				params[0x78 / 4] = listElem(l, 0xBE);
			}
			{
				const uint32_t l = cacheWord(0x3F0);
				cacheMark(0xDC); curMark(0x1D);
				params[0x7C / 4] = listElem(l, 0x39);
			}
			break;
		case 1:
			cacheMark(0xED);
			trigger(1);
			if (saved()) return;
			{
				const uint32_t l = cacheWord(0x410);
				cacheMark(0xE4); curMark(0x1A);
				params[0x70 / 4] = listElem(l, 1);
			}
			{
				const uint32_t l = cacheWord(0x3F0);
				cacheMark(0xDC); curMark(0x1C);
				params[0x78 / 4] = listElem(l, 0xBD);
			}
			{
				const uint32_t l = cacheWord(0x3F0);
				cacheMark(0xDC); curMark(0x1D);
				params[0x7C / 4] = listElem(l, 0x39);
			}
			break;
		case 2:
			cacheMark(0xED);
			trigger(2);
			if (saved()) return;
			{
				const uint32_t l = cacheWord(0x410);
				cacheMark(0xE4); curMark(0x1B);
				params[0x74 / 4] = listElem(l, 0);
			}
			{
				const uint32_t l = cacheWord(0x410);
				cacheMark(0xE4); curMark(0x1A);
				params[0x70 / 4] = listElem(l, 1);
			}
			{
				const uint32_t l = cacheWord(0x3F0);
				cacheMark(0xDC); curMark(0x1C);
				params[0x78 / 4] = listElem(l, 0xBC);
			}
			curMark(0x1D);
			params[0x7C / 4] = 0;
			break;
		case 3:
			cacheMark(0xED);
			trigger(3);
			if (saved()) return;
			{
				const uint32_t l = cacheWord(0x410);
				cacheMark(0xE4); curMark(0x1B);
				params[0x74 / 4] = listElem(l, 0);
			}
			{
				const uint32_t l = cacheWord(0x410);
				cacheMark(0xE4); curMark(0x1A);
				params[0x70 / 4] = listElem(l, 1);
			}
			{
				const uint32_t l = cacheWord(0x3F0);
				cacheMark(0xDC); curMark(0x1C);
				params[0x78 / 4] = listElem(l, 0xBD);
			}
			curMark(0x1D);
			params[0x7C / 4] = 0;
			{
				const uint32_t l = cacheWord(0x3F0);
				cacheMark(0xDC); curMark(0x1E);
				params[0x80 / 4] = listElem(l, 0x87);
			}
			return;
		case 4:
			cacheMark(0xED);
			trigger(4);
			if (saved()) return;
			{
				const uint32_t l = cacheWord(0x410);
				cacheMark(0xE4); curMark(0x1A);
				params[0x70 / 4] = listElem(l, 2);
			}
			{
				const uint32_t l = cacheWord(0x3F0);
				cacheMark(0xDC); curMark(0x1C);
				params[0x78 / 4] = listElem(l, 0x86);
			}
			curMark(0x1D);
			params[0x7C / 4] = 0;
			{
				const uint32_t l = cacheWord(0x3F0);
				cacheMark(0xDC); curMark(0x1E);
				params[0x80 / 4] = listElem(l, 0x85);
			}
			return;
		case 5:
		case 6:
		case 7:
			cacheMark(0xED);
			trigger(mode);
			if (saved()) return;
			{
				const uint32_t l = cacheWord(0x410);
				cacheMark(0xE4); curMark(0x1B);
				params[0x74 / 4] = listElem(l, 0);
			}
			{
				const uint32_t l = cacheWord(0x410);
				cacheMark(0xE4); curMark(0x1A);
				params[0x70 / 4] = listElem(l, 1);
			}
			{
				const uint32_t l = cacheWord(0x3F0);
				cacheMark(0xDC); curMark(0x1C);
				params[0x78 / 4] = listElem(l, 0x82);
			}
			curMark(0x1D);
			params[0x7C / 4] = 0;
			break;
		default:
			return;
		}
		curMark(0x1E);
		params[0x80 / 4] = 0;
	}

	//  Purpose: paired state for method 0x4E4 (@8486D0, objdump):
	//  journals 1 on the current node, stores args[0] to params+0x0C,
	//  runs Helper_847F20 (@0x847F20) and then the 0x62E110 flag
	//  helper under Common, with the Decrease tail (@0x48CD50).
	static void State_8486D0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(1);
			if (node->m_Parameters && args)
				node->m_Parameters[0xC / sizeof(uint32_t)] = *(const uint32_t*)args;
			Helper_847F20(thread);
			if (thread && !thread->HasCallStackRef())
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Node* target = node;
				Helper_62E110(thread, (int*)&target);
			}
		}
		if (thread)
			thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E5 (@848730, objdump):
	//  draws one Rand_number (@0x484FA0 on tBuiltin); above 0.5 it
	//  draws three more and builds args.xyz + rand.xyz, otherwise
	//  three more and args.xyz - rand.xyz. Journals marker 8 on this
	//  node's params[0x18] node, stores the vector into its
	//  params+0x28/+0x2C/+0x30, then installs
	//  Handler_843EB0 -> Handler_844310 via the 0x48CDF0 phase(-1)
	//  wrapper with GlobalScriptsArray[24] (@0xA3B804). Tail
	//  Decrease (@0x48CD50).
	static void State_848730(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		const float* const argF = (const float*)args;

		float rnd = 0.0f;
		if (tBuiltin)
			tBuiltin->Rand_number(&rnd);

		float vec[3] = {0.0f, 0.0f, 0.0f};
		float r1 = 0.0f, r2 = 0.0f, r3 = 0.0f;
		if (tBuiltin)
		{
			tBuiltin->Rand_number(&r1);
			tBuiltin->Rand_number(&r2);
			tBuiltin->Rand_number(&r3);
		}
		if (rnd > 0.5f)
		{
			vec[0] = (argF ? argF[0] : 0.0f) + r1;
			vec[1] = (argF ? argF[1] : 0.0f) + r2;
			vec[2] = (argF ? argF[2] : 0.0f) + r3;
		}
		else
		{
			vec[0] = (argF ? argF[0] : 0.0f) - r1;
			vec[1] = (argF ? argF[1] : 0.0f) - r2;
			vec[2] = (argF ? argF[2] : 0.0f) - r3;
		}

		Node* const n18 = ParamNode(node, 0x18);
		if (n18)
			n18->_86B4B0(8);
		if (n18 && n18->m_Parameters)
		{
			n18->m_Parameters[0x28 / sizeof(uint32_t)] = *(const uint32_t*)&vec[0];
			n18->m_Parameters[0x2c / sizeof(uint32_t)] = *(const uint32_t*)&vec[1];
			n18->m_Parameters[0x30 / sizeof(uint32_t)] = *(const uint32_t*)&vec[2];
		}

		thread->StoreMethodInformation(&Handler_843EB0, -1, &Handler_844310,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[24]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E6 (@8489F0, objdump):
	//  reads property 0x372 (@0x86A6A0) of this node's params[0x24]
	//  node, polls property 4 (@0x869E80) on the result, journals 3
	//  on params[0x18] and stores the poll into its params+0x14,
	//  journals 8, copies args[0..2] into its params+0x28/+0x2C/
	//  +0x30, then installs Handler_843EB0 -> Handler_845960 via
	//  the 0x48CDF0 phase(-1) wrapper with GlobalScriptsArray[24].
	//  Tail Decrease (@0x48CD50).
	static void State_8489F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t prop = 0;
			Node* const pollSource = (Node*)(uintptr_t)node->m_Parameters[0x24 / sizeof(uint32_t)];
			if (pollSource)
				pollSource->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop);

			uint32_t poll = 0;
			PollWord_869E80((Node*)(uintptr_t)prop, 4, poll);

			Node* const n18 = ParamNode(node, 0x18);
			if (n18)
			{
				n18->_86B4B0(3);
				if (n18->m_Parameters)
					n18->m_Parameters[0x14 / sizeof(uint32_t)] = poll;
				n18->_86B4B0(8);
				if (n18->m_Parameters && args)
				{
					const uint32_t* const argWords = (const uint32_t*)args;
					n18->m_Parameters[0x28 / sizeof(uint32_t)] = argWords[0];
					n18->m_Parameters[0x2c / sizeof(uint32_t)] = argWords[1];
					n18->m_Parameters[0x30 / sizeof(uint32_t)] = argWords[2];
				}
			}
		}

		thread->StoreMethodInformation(&Handler_843EB0, -1, &Handler_845960,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[24]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E7 (@845300, objdump):
	//  clears UserType bit 0x40, removes this node from the ignore list
	//  of params[0x18]'s params[0x14] node (@0x88F450), then polls the
	//  Cache params[0x264]/params[0x10] node property 0xC and
	//  TriggerScript(0x4F, 0x102, {1.0f}) on the result. With no saved
	//  callstack ref it polls again, runs the 0x62E140 flag helper under
	//  Common, sets the node flag bit 2 (@0x500BE0), TriggerScript
	//  (0x49, 0xFB, {params[0x58]}) on params[0x80], triggers 0x67 on
	//  params[0x18]'s params[0x0C] node, journals 8, clears params[0x28]
	//  and installs Handler_843EB0 -> Handler_844310 via the 0x48CDF0
	//  phase(-1) wrapper with GlobalScriptsArray[24]. Tail Decrease.
	static void State_845300(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		node->SetUserType(node->GetUserType() & ~0x40);

		Node* const n18 = ParamNode(node, 0x18);
		if (n18 && n18->m_Parameters && n18->m_Parameters[0x14 / sizeof(uint32_t)] != 0)
		{
			Node* const n14 = (Node*)(uintptr_t)n18->m_Parameters[0x14 / sizeof(uint32_t)];
			int ignoreArg[1] = {(int)(uintptr_t)node};
			if (n14)
				n14->RemoveIgnoreNode(ignoreArg);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		Node* const target = ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10);
		uint32_t poll = 0;
		PollWord_869E80(target, 0xc, poll);
		if (Node* const polled = (Node*)(uintptr_t)poll)
		{
			float vec[4] = {1.0f, 0.0f, 0.0f, 0.0f};
			polled->TriggerScript(0x4f, 0x102, (const uint8_t*)vec);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		PollWord_869E80(target, 0xc, poll);
		{
			int slot = (int)poll;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &slot);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			const uint32_t flags = node->m_Flags.m_Flags & 0xFFF;
			if (((flags >> 2) & 1) == 0)
				node->SetFlags((int)(flags + 4));
		}

		if (Node* const n80 = ParamNode(node, 0x80))
		{
			const uint32_t word58 = ParamWord(node, 0x58);
			float vec[4] = {*(const float*)&word58, 0.0f, 0.0f, 0.0f};
			n80->TriggerScript(0x49, 0xfb, (const uint8_t*)vec);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}

		if (Node* const nc = ParamNode(n18, 0x0c))
			nc->TriggerGlobalScript(0x67, nullptr);

		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		node->_86B4B0(8);
		params[0x28 / sizeof(uint32_t)] = 0;
		thread->StoreMethodInformation(&Handler_843EB0, -1, &Handler_844310,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[24]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E8 (@8454A0, objdump):
	//  clears thread local slot0 ([[thread+8]+4][CurrentLocalOffset])
	//  then the Decrease tail (@0x48CD50).
	static void State_8454A0(ScriptThread* thread, void*)
	{
		thread->CurrentLocalSlot(0) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E9 (@8454C0, objdump):
	//  sets UserType bit 0x40, sends -6 to the Cache params[0x26C]
	//  node and -7 {.., 1} to Cache params[0x27C], then copies the
	//  world position/orientation of the params[0x24] node's
	//  property-0x17/5 chain (or of its property 0x69F node when that
	//  poll is zero) onto this node (@0x88CA80/@0x88E600 and
	//  @0x88CAE0/@0x88E660). After each stage a saved callstack ref
	//  bails. Then clears flag 4 through the 0x62E1B0 helper under
	//  Common, direct-sends -6 to params[0x18], triggers 0x4E2 on the
	//  polled node when params[0x0C] is 5/6/7, journals 8 and clears
	//  params[0x28]. Tail Decrease (@0x48CD50).
	static void State_8454C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;

		node->SetUserType(node->GetUserType() | 0x40);

		auto pollProp = [](Node* src, uint32_t prop) -> Node*
		{
			uint32_t value = 0;
			PollWord_869E80(src, prop, value);
			return (Node*)(uintptr_t)value;
		};
		auto getPropNode = [](Node* src, uint32_t prop) -> Node*
		{
			uint32_t value = 0;
			if (src)
				src->GetScriptEntityPropertyValue((int)prop, (uint8_t*)&value);
			return (Node*)(uintptr_t)value;
		};

		{
			//  Native spills the send target into a local; the arg block
			//  starts at the following word ({CurrentScriptNode}).
			uint32_t argBuf[2] = {(uint32_t)(uintptr_t)node, 0};
			SendScript869E60(ParamNode(CacheScriptNode, 0x26c), -6, argBuf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		{
			uint32_t argBuf[3] = {(uint32_t)(uintptr_t)node, 1, 0};
			SendScript869E60(ParamNode(CacheScriptNode, 0x27c), -7, argBuf);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			Node* const src = ParamNode(node, 0x24);
			Node* const chain = pollProp(pollProp(src, 0x17), 5);
			if (chain)
			{
				Vector4f pos;
				chain->GetWorldPos(pos);
				node->SetWorldPos((int*)&pos);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				int quat[4] = {0, 0, 0, 0};
				Node* const chain2 = pollProp(pollProp(src, 0x17), 5);
				if (chain2)
					chain2->GetWorldOrient(quat);
				node->SetWorldOrient(*reinterpret_cast<Orientation*>(quat));
			}
			else
			{
				Node* const propNode = getPropNode(src, 0x69f);
				if (propNode)
				{
					Vector4f pos;
					propNode->GetWorldPos(pos);
					node->SetWorldPos((int*)&pos);
				}
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
				int quat[4] = {0, 0, 0, 0};
				Node* const propNode2 = getPropNode(src, 0x69f);
				if (propNode2)
					propNode2->GetWorldOrient(quat);
				node->SetWorldOrient(*reinterpret_cast<Orientation*>(quat));
			}
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			uint32_t pair[2] = {(uint32_t)(uintptr_t)node, 4};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
		}
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		SendScript869E60(ParamNode(node, 0x18), -6, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}

		{
			const uint32_t mode = params[0x0c / sizeof(uint32_t)];
			if (mode == 7 || mode == 6 || mode == 5)
			{
				Node* const polled = pollProp(ParamNode(node, 0x24), 0x17);
				uint32_t trigBuf[4] = {0, 0, 0, 0};
				if (polled)
					polled->TriggerGlobalScript(0x4e2, trigBuf);
				if (thread->HasCallStackRef())
				{
					thread->DecreaseStateMessageCount();
					return;
				}
			}
		}

		node->_86B4B0(8);
		params[0x28 / sizeof(uint32_t)] = 0;

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: read one parameters word (byte offset) of a node;
	//  zero when the node or its parameters are missing (port
	//  guard; native dereferences directly).
	static uint32_t ParamWord(Node* node, int byteOffset)
	{
		return (node && node->m_Parameters)
			? node->m_Parameters[byteOffset / sizeof(uint32_t)]
			: 0;
	}

	//  Purpose: read a Node* stored at a node's parameters
	//  byteOffset; nullptr when the slot holds no plausible node
	//  pointer (template slots can still hold serialized ids;
	//  Node::TriggerGlobalScript guard precedent).
	static Node* ParamNode(Node* node, int byteOffset)
	{
		Node* result = (Node*)(uintptr_t)ParamWord(node, byteOffset);
		if (!result || (uintptr_t)result < 0x1000000 || ((uintptr_t)result & 3) != 0)
			return nullptr;
		return result;
	}

	//  Purpose: poll one entity property word (@0x869E80 thunk):
	//  Script->GetEntityPropertyValue(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->GetEntityPropertyValue(node, propertyIndex, (int*)&out);
	}

	//  Purpose: direct script send (@0x869E60 thunk): forwards to
	//  the target node's script _48A7E0(node, scriptId, args).
	static void SendScript869E60(Node* node, int scriptId, void* args)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->_48A7E0(node, scriptId, args);
	}

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	//  Destroyable_Object Helper_465AA0 copy).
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

	//  Purpose: float cosine (@0x4659A0): sin(x + pi/2).
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: native @0x62BB80 angle helper: buf[0] =
	//  buf[1] * 2*pi / 360 (degrees to radians; HUD_on_foot_root copy).
	static void Helper_62BB80(ScriptThread*, float* buf)
	{
		if (!buf)
			return;
		buf[0] = buf[1] * 2.0f * 3.1415927410125732f * 0.0027777778450399637f;
	}

	//  Purpose: native @0x62E110 flag helper (per-file copy, AA_chain_gun
	//  precedent): bail when CommonScriptNode has no params, Common
	//  params+0x88 is set, or target null; else clear the low flag bit
	//  (SetFlags(flags & 0xFFE)).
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

	//  Purpose: native @0x62E140 flag helper (per-file copy): bail
	//  when target equals CurrentScriptNode params+0x84, params+0x88
	//  != 0, or target null; else SetFlags((flags & 0xFFE) | 1).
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

	//  Purpose: native @0x62E180 flag helper (per-file copy): when
	//  pair[0] is a node, SetFlags((flags & 0xFFF) | pair[1]) via the
	//  @0x500BE0 thunk.
	static void Helper_62E180(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: native @0x62E1B0 flag helper (per-file copy): when
	//  pair[0] is a node, SetFlags((flags & ~pair[1]) & 0xFFF).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~pair[1]) & 0xFFF));
	}

	//  Purpose: native @0x844020 init helper (cdecl (thread, out),
	//  called only by State_8442C0): journals 5/7 and clears
	//  params+0x1C/+0x24, then journals 9..0x12 storing the tuning
	//  constants 3,4,6,3,5,2,5,7.5,3,3 into params+0x2C..+0x50.
	//  Computes cos(50) and cos(10) (degrees via @0x62BB80, cosine
	//  @0x4659A0) into params+0x68/+0x6C, resolves "MoveCtrl",
	//  "TargetCtrl", "Smoke", "Muzzle" via FindNode_Impl (journals
	//  4/6/0x13/0x14) into params+0x18/+0x20/+0x54/+0x58, sets node
	//  flag bit 2 (@0x500BE0), then *out = 1. A saved callstack ref
	//  after any step returns early with *out untouched.
	static void Helper_844020(ScriptThread* thread, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;

		auto journal = [&](int marker) { node->_86B4B0((uint32_t)marker); };
		auto setConst = [&](int marker, int off, float value)
		{
			params[off / sizeof(uint32_t)] = *(const uint32_t*)&value;
			journal(marker);
		};

		journal(5);
		params[0x1c / sizeof(uint32_t)] = 0;
		journal(7);
		params[0x24 / sizeof(uint32_t)] = 0;
		journal(9);
		setConst(0xa, 0x2c, 3.0f);
		setConst(0xb, 0x30, 4.0f);
		setConst(0xc, 0x34, 6.0f);
		setConst(0xd, 0x38, 3.0f);
		setConst(0xe, 0x3c, 5.0f);
		setConst(0xf, 0x40, 2.0f);
		setConst(0x10, 0x44, 5.0f);
		setConst(0x11, 0x48, 7.5f);
		setConst(0x12, 0x4c, 3.0f);
		{
			const float three = 3.0f;
			params[0x50 / sizeof(uint32_t)] = *(const uint32_t*)&three;
		}

		{
			float buf[2] = {0.0f, 50.0f};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62BB80(thread, buf);
			buf[0] = Helper_4659A0(buf[0]);
			journal(0x18);
			params[0x68 / sizeof(uint32_t)] = *(const uint32_t*)&buf[0];
		}
		if (thread->HasCallStackRef())
			return;

		{
			float buf[2] = {0.0f, 10.0f};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62BB80(thread, buf);
			buf[0] = Helper_4659A0(buf[0]);
			journal(0x19);
			params[0x6c / sizeof(uint32_t)] = *(const uint32_t*)&buf[0];
		}
		if (thread->HasCallStackRef())
			return;

		auto findNode = [&](const char* name, int marker, int off)
		{
			int found[2] = {0, (int)name};
			node->FindNode_Impl(found);
			journal(marker);
			params[off / sizeof(uint32_t)] = (uint32_t)found[0];
		};
		findNode("MoveCtrl", 4, 0x18);
		if (thread->HasCallStackRef())
			return;
		findNode("TargetCtrl", 6, 0x20);
		if (thread->HasCallStackRef())
			return;
		findNode("Smoke", 0x13, 0x54);
		if (thread->HasCallStackRef())
			return;
		findNode("Muzzle", 0x14, 0x58);
		if (thread->HasCallStackRef())
			return;

		{
			const uint32_t flags = node->m_Flags.m_Flags & 0xFFF;
			if (((flags >> 2) & 1) == 0)
				node->SetFlags((int)(flags + 4));
		}
		if (out)
			*out = 1;
	}

	//  Purpose: AddScriptProperty (@0x869EA0) with null guards;
	//  stores one dword property on the target node.
	static void AddProp869EA0(Node* node, uint32_t propertyIndex, int value)
	{
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->AddScriptProperty(propertyIndex, (const uint32_t*)&value);
	}

	//  Purpose: indexed element of a params list chain (native
	//  idiom shared by the Root helpers): base = *(*(listWord+4)+4),
	//  element = *(base + (*(int32*)(listType+0x24) * index) * 4).
	//  Null chain links return nullptr (port guard; native
	//  dereferences directly).
	static Node* ElemAt(uint32_t listWord, int index, DataType* listType)
	{
		if (!listWord || !listType)
			return nullptr;
		const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
		if (!mid)
			return nullptr;
		const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
		if (!base)
			return nullptr;
		const int32_t scale = *(const int32_t*)((const char*)listType + 0x24);
		return (Node*)(uintptr_t)(*(const uint32_t*)(uintptr_t)(
			base + (uint32_t)(scale * index) * 4));
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: documented no-op stubs for misc script-local
	//  helpers not decoded in-session (called at state tails
	//  with (thread)/(thread, &out) shapes; output buffers
	//  stay zero-initialised at call sites).
	static void HelperStubMisc(ScriptThread*, uint32_t*)
	{
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("weapon_shell", "Model", false, true);

		//  *(inst+0x60) = 0x843D10 (native ctor).
		inst->SetField60(&Handler_843D10);

		inst->AddMember(0x373, (char*)"14", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x110f, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0x1110, nullptr, 0);
		inst->AddMember(0x110b, nullptr, 0);
		inst->AddMember(0x1111, nullptr, 0);
		inst->AddMember(0x110c, nullptr, 0);
		inst->AddMember(0x1112, nullptr, 0);
		inst->AddMember(0x1108, nullptr, 0);
		inst->AddMember(0x1113, nullptr, 0);
		inst->AddMember(0x110d, nullptr, 0);
		inst->AddMember(0x1114, nullptr, 0);
		inst->AddMember(0x1115, nullptr, 0);
		inst->AddMember(0x1116, nullptr, 0);
		inst->AddMember(0x1117, nullptr, 0);
		inst->AddMember(0x1118, nullptr, 0);
		inst->AddMember(0x1119, nullptr, 0);
		inst->AddMember(0x1109, nullptr, 0);
		inst->AddMember(0x110a, nullptr, 0);
		inst->AddMember(0x111a, nullptr, 0);
		inst->AddMember(0x111b, nullptr, 0);
		inst->AddMember(0x5cb, nullptr, 0);
		inst->AddMember(0x110e, nullptr, 0);
		inst->AddMember(0x111c, nullptr, 0);
		inst->AddMember(0x111d, nullptr, 0);
		inst->AddMember(0x111e, nullptr, 0);

		inst->AddMethod(0xd7, &Handler_844310, &State_845840);
		inst->AddMethod(0xd7, &Handler_845960, &State_845FD0);
		inst->AddMethod(0x13a, &Handler_843D10, &State_8442C0);
		inst->AddMethod(0x13b, &Handler_843D10, &State_843E40);
		inst->AddMethod(0x13c, &Handler_843D10, &State_843D80);
		inst->AddMethod(0x161, &Handler_843D10, &State_843FB0);
		inst->AddMethod(0x1d7, &Handler_844310, &State_845240);
		inst->AddMethod(0x4db, &Handler_844310, &State_848AA0);
		inst->AddMethod(0x4db, &Handler_845960, &State_848C40);
		inst->AddMethod(0x4e4, &Handler_843EB0, &State_8486D0);
		inst->AddMethod(0x4e5, &Handler_843EB0, &State_848730);
		inst->AddMethod(0x4e6, &Handler_843EB0, &State_8489F0);
		inst->AddMethod(0x4e7, &Handler_844310, &State_845300);
		inst->AddMethod(0x4e8, &Handler_844310, &State_8454A0);
		inst->AddMethod(0x4e9, &Handler_844310, &State_8454C0);

		inst->AddLocal(&Handler_843D10, nullptr);
		inst->AddLocal(&Handler_843EB0, nullptr);
		inst->AddLocal(&Handler_844310, tTRUTH);
		inst->AddLocal(&Handler_844310, tNUMBER);
		inst->AddLocal(&Handler_844310, tNUMBER);
		inst->AddLocal(&Handler_844310, tTRUTH);
		inst->AddLocal(&Handler_844310, tVECTOR);
		inst->AddLocal(&Handler_844310, tVECTOR);
		inst->AddLocal(&Handler_845960, tVECTOR);
		inst->AddLocal(&Handler_845960, tVECTOR);
		inst->AddLocal(&Handler_845960, tTRUTH);

		inst->CalculateSize();
		
		return inst;
	};
};

weapon_shell::Create();
