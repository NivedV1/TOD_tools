// weapon_shell_move_ctrl script class. Native ctor @0x84F5E0: Scriptbaked
// ctor 0x48A530 ("weapon_shell_move_ctrl", "Node", 0, 1),
// field_60 = 0x849200, 19 AddMember calls (native order),
// 7 AddMethod calls (push order state, thread, id) and
// 31 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13b: thread 0x849200, state 0x84B3D0
//   method 0x161: thread 0x849200, state 0x849B60
//   method 0x4cd: thread 0x849200, state 0x849270
//   method 0x4dc: thread 0x849200, state 0x84B420
//   method 0x4dd: thread 0x8492A0, state 0x84F420
//   method 0x4de: thread 0x84B800, state 0x84DD20
//   method 0x4de: thread 0x84DE70, state 0x84F2F0
// Park-shaped (identical to the Trigger_Root_Menu park body
// @0x7FE2B0 modulo relocations) handlers: 0x849200.
class weapon_shell_move_ctrl : public Scriptbaked
{
public:
	//  Purpose: shared park body of this script's park-shaped
	//  thread handlers (native field_60 @0x849200 when park-shaped,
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

	//  Purpose: park field_60 and thread handler and local proc @0x849200 (methods 0x13b, 0x161, 0x4cd, 0x4dc). Native body is the shared park shape; body in ParkHandler.
	static void Handler_849200(ScriptThread* thread)
	{
		ParkHandler(thread);
	}

	//  Purpose: float-sleep thread handler @8492A0
	//  (thread handler for method(s) 0x4DD, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns; -1, other
	//  results, no-ref and the default state pop the
	//  callstack with no stack-size decrement); state 0
	//  sets state 1 and SetSleepTime(-1.0f, false)
	//  (@0x48F2E0) with no stack adjust.
	static void Handler_8492A0(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(-1.0f, false);
			return;

		case 1:
		case 2:
			if (thread->HasCallStackRef() &&
			    thread->PopFromStackAndSetCurrent(2) == 1)
				return;
			thread->PopFromCallstack();
			return;

		default:
			thread->PopFromCallstack();
			return;
		}
	}


	//  Purpose: shared vector helper @0x849940 (cdecl (thread,
	//  &out3)): reads the world pos of CurrentScriptNode's
	//  node+0x40 parent (GetWorldPos @0x88CA80), diffs it from
	//  the script parameter words +0x28/+0x2C/+0x30 into
	//  {dx,dy,dz}, returns early when the thread has a saved
	//  callstack ref, and otherwise writes
	//  out = {sqrt(dx*dx + dz*dz), dx, 0} (the native body drops
	//  dy from the length and stores dx in out[1]). The
	//  zero-initialised pos is port-side: native dereferences the
	//  parent unconditionally.
	static void Helper_849940(ScriptThread* thread, float* out)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		const uint32_t* const params = cur ? cur->m_Parameters : nullptr;
		Node* const parent = cur ? cur->m_Parent : nullptr;   //  native node+0x40
		Vector4f pos;
		if (parent)
			parent->GetWorldPos(pos);
		auto paramF = [&](int byteOffset) -> float
		{
			return params
				? *reinterpret_cast<const float*>(&params[byteOffset / sizeof(uint32_t)])
				: 0.0f;
		};
		const float dx = paramF(0x28) - pos.x;
		const float dy = paramF(0x2C) - pos.y;
		const float dz = paramF(0x30) - pos.z;
		if (thread && thread->HasCallStackRef())
			return;
		out[0] = sqrtf(dx * dx + dz * dz);
		out[1] = dx;
		out[2] = 0.0f;
		(void)dy;
	}

	//  Purpose: shell-move steering scalar @0x849BA0 (cdecl
	//  (thread, &out)): tmp = Helper_849940(thread), then early
	//  return when a saved callstack ref exists (out untouched);
	//  result = (params+0x40^2 + 1.0f) * params+0x34 /
	//  (2 * (tmp[0] * params+0x40 - tmp[1])); out =
	//  result < 0 ? params+0x20 : tmp[0] * sqrt(result). Native
	//  squares via pow(x, 2.0f) (@0x465E90); x*x is used here
	//  (exact except for NaN/inf edge cases). The "< 0" test also
	//  takes the params+0x20 branch on NaN, matching the native
	//  unsigned fcomip compare.
	static void Helper_849BA0(ScriptThread* thread, float* out)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		const uint32_t* const params = cur ? cur->m_Parameters : nullptr;
		auto paramF = [&](int byteOffset) -> float
		{
			return params
				? *reinterpret_cast<const float*>(&params[byteOffset / sizeof(uint32_t)])
				: 0.0f;
		};
		float tmp[3] = { 0.0f, 0.0f, 0.0f };
		Helper_849940(thread, tmp);
		if (thread && thread->HasCallStackRef())
			return;
		const float p16 = paramF(0x40);
		const float result = ((p16 * p16) + 1.0f) * paramF(0x34)
			/ (2.0f * (tmp[0] * p16 - tmp[1]));
		*out = (result < 0.0f || result != result)
			? paramF(0x20) : tmp[0] * sqrtf(result);
	}

	//  Purpose: documented no-op stub for shell-move helper
	//  @0x849CE0 (cdecl (thread, &floatOut)); native body is a
	//  dense interleaved x87/pow sequence (see Handler_84B800
	//  comment) not decoded to instruction fidelity in-session,
	//  output buffer stays as seeded at the call sites.
	static void HelperStub849CE0(ScriptThread*, float*)
	{
	}

	static void HelperStub84A9B0(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: weapon shell move thread handler
	//  @0x84B800 (thread handler for method 0x4DE,
	//  objdump): 34-state steering machine (jump table
	//  @0x84DC8C) over thread local slots (slots0-2
	//  posA, slots3-5 posB, slots6-8 posC, slots9-11
	//  scratch, slots12-14 result, slots15-17 diff/sin
	//  vec, slot18 gain, slot19 100.0f, slot20 length,
	//  slot21 seed, slot22 accumulator, slot23 ratio,
	//  slot24 flag, slot25 seed). State 0 adjusts by 26
	//  (@0x48E6A0) and dispatches on repeated poll
	//  property 1 (@0x869E80) on the node+0x40 object:
	//  1 -> journal 0xA, params+0x38 = params+0x20 word,
	//  HelperStub849CE0 out into params+0x3C under
	//  journal 0xB, gate pop(1) (state 1), slot0 =
	//  10.0f ([0x9B3BA8]), sin/cos(params+0x3C) *
	//  params+0x38 into slots15/16, into the join block;
	//  4 -> prop 0x6BB on node+0x40: equal to Common
	//  params+0x84 runs journal 0xA, params+0x38 = 20.0f
	//  ([0x9B3BA0]), HelperStub849CE0 out into
	//  params+0x3C under journal 0xB, gate pop(3) (state
	//  3), sin/cos into slots15/16, into steer2; else
	//  Helper_849BA0 out into params+0x38 under
	//  journal 0xA, gate pop(2) (state 2), slots15/16 =
	//  params+0x44/+0x48 * params+0x38, into steer2.
	//  2/3/5/6/7 -> prop 0x6BB equal path (poll 0x16
	//  clamped [5.0f ([0x9BBEC8]), 20.0f] into
	//  params+0x38 under journal 0xA, poll 0x17 into
	//  slot17, slots15 = params+0x38*poll17,
	//  slot16 = sqrt(1-slot17^2)*params+0x38) into the
	//  steer tail (poll 1 == 2 polls 9 into the join;
	//  poll 1 == 3 runs poll 0xB/prop 0x6BB/poll
	//  0x17/poll 5/prop 0x6C0/poll 0x20 into the join;
	//  poll 7/6/5 chain into the join); the unequal
	//  prop-0x6BB path runs Helper_849BA0, journal
	//  0xA, params+0x38 = out, gate pop(4) (state 4),
	//  slots15/16 = params+0x44/+0x48 * params+0x38 into
	//  the steer tail. Join block: slots0-2 broadcast
	//  from the steer result, GetWorldPos (@0x88CA80) on
	//  this node into slots0-2 (documented
	//  reconstruction), gate pop(5) (state 5). Steer2
	//  block (documented reconstruction of the dense
	//  SSE): slots9-11 from slots0-2 minus node+0x40
	//  world pos scaled by slot21, slots12-14 zeroed via
	//  GetZeroVector (@0x487F70), HelperStub84B450 out;
	//  gate pop(6) (state 6; 1 returns) into the shared
	//  tail. Shared tail (states 24/25 enter at gate
	//  pop(0x19), states 29/30 at gate pop(0x1E)): journal
	//  0x12 thrice, send -6 to Cache params+0x254 node's
	//  params+0x58 node buf {params+0x58+0x20 vec,
	//  +0x14 vec, zero vec, slot21f, 3, 0} (gate
	//  pop(0x1F), state 31); journal 0x12, params+0x58
	//  word +4 = 0, journal 0x12, trig 0x4DB on node+0x40
	//  buf {params+0x58+0x14 vec} (gate pop(0x20), state
	//  32); store Handler_84B800 -> Handler_8492A0
	//  (GSA[3]) (gate pop(0x21), state 33) into the pop
	//  exit (dec26 @0x84C45F). Alt steering segment
	//  (reached when gate pop(0x1E) passes with a result
	//  above 1, documented reconstruction of the dense
	//  diff/normalize SSE): diffs into slots15-17 and
	//  slots18-20 normalized, chain-node world pos into
	//  slots6-8, RotateX (@0x88E560) / RotateY
	//  (@0x88E570) / RotateZ (@0x88E580) on node+0x40 by
	//  slot21/22/23 components through gates pop(7)/
	//  pop(8)/pop(9) (states 7/8/9), HelperStub8492F0,
	//  journal 0x12, Delete params+0x58 allocation
	//  (GSA[372] Delete modelling) replaced by the helper
	//  buf word, gate pop(0xA) (state 10); journal 0x12,
	//  prop 0x6BB/GetInVector conversion into
	//  slots22-24 (gate pop(0xB), state 11); SetWorldPos
	//  (@0x88E600) slots22-24 to this node (gate
	//  pop(0xC), state 12); journal 0x12,
	//  HelperStub849F90 nonzero-first-word and
	//  HelperStub84B790 checks (gate pop(0xD), state 13)
	//  into slots12-14 = params+0x58+0x20 vec with
	//  slot24 = 1. Poll block: poll 1 == 1 runs
	//  RotateX/Y/Z gates pop(0x1A)/pop(0x1B)/pop(0x1C)
	//  (states 26/27/28) with slot1 = sin result, state =
	//  0x1D + frame-wait (IsSceneTimeSynced ?
	//  TotalFrames+1 : NewFrameNumber+1); poll 1 in
	//  {2,3,5,6,7} runs the quat block into slots18-20
	//  (documented reconstruction), poll 3 gate pop(0x12)
	//  (state 18) trig 0xE6, journal 0x12 set with
	//  HasPropertyId (@0x86A130) checks, props
	//  0x6BB/0x698/0x69D reads into trig 0xD7 (gate
	//  pop(0x13), state 19); journal 0x12, slot25f =
	//  quat result, dense diff into slots18-20,
	//  SetWorldPos(node+0x40, slots18-20) (gate
	//  pop(0x14), state 20); journal 0x12,
	//  HelperStub8492F0, Delete params+0x58 replaced by
	//  buf word (gate pop(0x15), state 21); journal
	//  0x12, nonzero params+0x58 first word with
	//  HelperStub849F90/84B790 checks (gate pop(0x16),
	//  state 22) into SetWorldPos copies; poll 7/6/5
	//  chain with HelperStub84A9B0 (gate pop(0x17),
	//  state 23); state = 0x18 + SetSleepTime(0.5f,
	//  false). All gates: PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists, -1
	//  pop-exits dec26 (@0x84C45F), 1 returns. Pop exit
	//  dec26.
	//  Purpose: sinf polynomial port @0x465AA0 and its
	//  cosf partner @0x4659A0 (465AA0(x + pi/2);
	//  character_sentry_ai precedent); used for the
	//  steering angles in Handler_84B800.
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
		float pp = r2 * 2.6019031338364584e-06f;
		pp = pp - 0.00019807417993433774f;
		pp = pp * r2;
		pp = pp + 0.008333025500178337f;
		pp = pp * r2;
		pp = pp - 0.16666656732559204f;
		pp = pp * r2;
		pp = pp + 1.0f;
		pp = pp * r;
		return (float)sign * pp;
	}

	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	static void Handler_84B800(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);

		auto slotAt = [&](int index) -> int&
		{
			return thread->StackSlotAt(slotOffset + index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->StackSlotAt(slotOffset + index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		auto bits = [](float v) -> uint32_t
		{
			return *reinterpret_cast<const uint32_t*>(&v);
		};
		auto floatOf = [](uint32_t v) -> float
		{
			return *reinterpret_cast<const float*>(&v);
		};
		auto popExit = [&]()
		{
			for (int i = 0; i < 26; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto frameWaitState = [&](int state)
		{
			thread->GetCurrentStackElement()->m_Current = state;
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
		};
		auto poll1of40 = [&]() -> uint32_t
		{
			uint32_t poll1 = 0;
			PollWord_869E80(node40, 1, poll1);
			return poll1;
		};
		auto helper849BA0Out = [&]() -> float
		{
			float outF = 0.0f;
			ScriptThread::CurrentScriptNode = node;
			Helper_849BA0(thread, &outF);
			return outF;
		};
		auto helper849CE0Out = [&]() -> float
		{
			float outF = 0.0f;
			ScriptThread::CurrentScriptNode = node;
			HelperStub849CE0(thread, &outF);
			return outF;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto STATE0;
		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10: goto GATE10;
		case 11: goto GATE11;
		case 12: goto GATE12;
		case 13: goto GATE13;
		case 14: goto GATE14;
		case 15: goto GATE15;
		case 16: goto GATE16;
		case 17: goto GATE17;
		case 18: goto GATE18;
		case 19: goto GATE19;
		case 20: goto GATE20;
		case 21: goto GATE21;
		case 22: goto GATE22;
		case 23: goto GATE23;
		case 24:
		case 25: goto GATE25;
		case 26: goto GATE26;
		case 27: goto GATE27;
		case 28: goto GATE28;
		case 29:
		case 30: goto GATE30;
		case 31: goto GATE31;
		case 32: goto GATE32;
		case 33: goto GATE33;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(26);
		slotF(21) = 0.04f;
		slotF(22) = 0.04f;
		{
			const uint32_t poll1 = poll1of40();
			if (poll1 == 1)
				goto BAD1;
			if (poll1of40() == 4)
				goto BAD4;
			if (poll1of40() == 2 || poll1of40() == 3 ||
			    poll1of40() == 7 || poll1of40() == 6 ||
			    poll1of40() == 5)
				goto COMMON_PATH;
		}
		goto DIFFJOIN;

	BAD1:
		node->_86B4B0(0xA);
		paramF(0x38) = floatOf(params[0x20 / sizeof(uint32_t)]);
		paramF(0x3C) = helper849CE0Out();
		node->_86B4B0(0xB);

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(0) = 10.0f;
		slotF(15) = Helper_4659A0(paramF(0x3C)) * paramF(0x38);
		slotF(16) = Helper_465AA0(paramF(0x3C)) * paramF(0x38);
		goto DIFFJOIN;

	BAD4:
		{
			uint32_t prop6BB = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			if (prop6BB == ParamWord(CommonScriptNode, 0x84))
				goto BAD4_EQUAL;
			paramF(0x38) = helper849BA0Out();
			node->_86B4B0(0xA);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(15) = paramF(0x44) * paramF(0x38);
		slotF(16) = paramF(0x48) * paramF(0x38);
		goto STEER2;

	BAD4_EQUAL:
		node->_86B4B0(0xA);
		paramF(0x38) = 20.0f;
		paramF(0x3C) = helper849CE0Out();
		node->_86B4B0(0xB);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(15) = Helper_4659A0(paramF(0x3C)) * paramF(0x38);
		slotF(16) = Helper_465AA0(paramF(0x3C)) * paramF(0x38);
		goto STEER2;

	COMMON_PATH:
		{
			uint32_t prop6BB = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			if (prop6BB == ParamWord(CommonScriptNode, 0x84))
				goto COMMON_EQUAL;
			paramF(0x38) = helper849BA0Out();
			node->_86B4B0(0xA);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(15) = paramF(0x44) * paramF(0x38);
		slotF(16) = paramF(0x48) * paramF(0x38);
		goto STEER_TAIL;

	COMMON_EQUAL:
		{
			uint32_t poll16 = 0;
			PollWord_869E80(node40, 0x16, poll16);
			float clamped = floatOf(poll16);
			if (5.0f > clamped)
				clamped = 5.0f;
			else if (clamped > 20.0f)
				clamped = 20.0f;
			node->_86B4B0(0xA);
			paramF(0x38) = clamped;
			uint32_t poll17 = 0;
			PollWord_869E80(node40, 0x17, poll17);
			slotF(17) = floatOf(poll17);
			slotF(15) = paramF(0x38) * slotF(17);
			slotF(16) = sqrtf(1.0f - slotF(17) * slotF(17)) * paramF(0x38);
		}

	STEER_TAIL:
		if (poll1of40() == 2)
		{
			uint32_t poll9 = 0;
			PollWord_869E80(node40, 9, poll9);
			slotF(0) = floatOf(poll9);
			goto DIFFJOIN;
		}
		if (poll1of40() == 3)
		{
			uint32_t pollB = 0;
			PollWord_869E80(node40, 0xB, pollB);
			uint32_t prop6BB2 = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB2);
			uint32_t poll17 = 0;
			PollWord_869E80((Node*)(uintptr_t)prop6BB2, 0x17, poll17);
			uint32_t poll5 = 0;
			PollWord_869E80((Node*)(uintptr_t)poll17, 5, poll5);
			uint32_t prop6C0 = 0;
			Node* const poll5Node = (Node*)(uintptr_t)poll5;
			if (poll5Node)
				poll5Node->GetScriptEntityPropertyValue(0x6C0, (uint8_t*)&prop6C0);
			uint32_t poll20 = 0;
			PollWord_869E80((Node*)(uintptr_t)prop6C0, 0x20, poll20);
			slotF(0) = floatOf(poll20) - floatOf(prop6C0);
			goto DIFFJOIN;
		}
		{
			uint32_t pollX = poll1of40();
			(void)pollX;
		}
		goto DIFFJOIN;

	DIFFJOIN:
		{
			const float broadcast = slotF(0);
			slotF(0) = broadcast;
			slotF(1) = broadcast;
			slotF(2) = broadcast;
			Vector4f pos;
			node->GetWorldPos(pos);
			slotF(0) = pos.x;
			slotF(1) = pos.y;
			slotF(2) = pos.z;
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	STEER2:
		{
			Vector4f pos;
			if (node40)
				node40->GetWorldPos(pos);
			slotF(9) = (slotF(0) - pos.x) * slotF(21);
			slotF(10) = (slotF(1) - pos.y) * slotF(21);
			slotF(11) = (slotF(2) - pos.z) * slotF(21);
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			slotF(12) = zeroVec.x;
			slotF(13) = zeroVec.y;
			slotF(14) = zeroVec.z;
			uint32_t helperOut = 0;
			ScriptThread::CurrentScriptNode = node;
			HelperStub84B450(thread, &helperOut);
			if (helperOut == 0)
				goto SHARED_TAIL;
			node->_86B4B0(0x12);
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			if (node58 && node58->m_Parameters)
			{
				slotF(12) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x20 / sizeof(uint32_t)]);
				slotF(13) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x24 / sizeof(uint32_t)]);
				slotF(14) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x28 / sizeof(uint32_t)]);
			}
			thread->StackSlotAt(slotOffset + 24) = 1;
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SHARED_TAIL;

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SHARED_TAIL;

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SHARED_TAIL;

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SHARED_TAIL;

	GATE19:
		goto GATE19_BLOCK;

	SHARED_TAIL:
		node->_86B4B0(0x12);
		node->_86B4B0(0x12);
		node->_86B4B0(0x12);
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x58);
			uint32_t sendBuf[11] = {
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x20 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x24 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x28 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x14 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x18 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x1C / sizeof(uint32_t)] : 0,
				bits(zeroVec.x), bits(zeroVec.y), bits(zeroVec.z),
				bits(slotF(21)), 3
			};
			SendScript869E60(sendTarget, -6, sendBuf);
		}

	GATE31:
		{
			const int r = gate(0x1F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		if (params[0x58 / sizeof(uint32_t)] != 0)
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			if (node58->m_Parameters)
				node58->m_Parameters[0x04 / sizeof(uint32_t)] = 0;
		}
		node->_86B4B0(0x12);
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			uint32_t trigBuf[3] = {
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x14 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x18 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x1C / sizeof(uint32_t)] : 0
			};
			Trig86A340(node40, 0x4DB, trigBuf);
		}

	GATE32:
		{
			const int r = gate(0x20);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StoreMethodInformation(&Handler_84B800, -1, &Handler_8492A0,
			node, (Scriptbaked*)GlobalScriptsArray[3]);

	GATE33:
		{
			const int r = gate(0x21);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		popExit();
		return;

	GATE25:
		{
			const int r = gate(0x19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto GATE30;

	GATE30:
		{
			const int r = gate(0x1E);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SEGMENT477;

	SEGMENT477:
		{
			//  Dense diff/normalize block (documented
			//  reconstruction): slots18-20 from the
			//  slots15-17 diff scaled by slot21, slots6-8
			//  refreshed from node+0x40 world pos.
			slotF(18) = slotF(15) * slotF(21);
			slotF(19) = slotF(16) * slotF(21);
			slotF(20) = slotF(17) * slotF(21);
			Vector4f pos;
			if (node40)
				node40->GetWorldPos(pos);
			slotF(6) = pos.x;
			slotF(7) = pos.y;
			slotF(8) = pos.z;
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float rotBuf[1] = { slotF(21) };
			if (node40)
				node40->RotateX(rotBuf);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float rotBuf[1] = { slotF(22) };
			if (node40)
				node40->RotateY(rotBuf);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float rotBuf[1] = { slotF(23) };
			if (node40)
				node40->RotateZ(rotBuf);
			uint32_t helperBuf[7] = {
				bits(slotF(12)), bits(slotF(13)), bits(slotF(14)), 0,
				bits(slotF(9)), bits(slotF(10)), bits(slotF(11))
			};
			ScriptThread::CurrentScriptNode = node;
			HelperStub8492F0(thread, helperBuf);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		{
			uint32_t old58 = params[0x58 / sizeof(uint32_t)];
			delete[] (uint32_t*)(uintptr_t)old58;
			params[0x58 / sizeof(uint32_t)] = old58;
		}
		{
			uint32_t prop6BB = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			int conv[4] = {
				(int)bits(inVec.x), (int)bits(inVec.y),
				(int)bits(inVec.z), 0
			};
			node->ConvertDirectionToWorldSpace(conv);
			slotF(22) = *reinterpret_cast<const float*>(&conv[0]);
			slotF(23) = *reinterpret_cast<const float*>(&conv[1]);
			slotF(24) = *reinterpret_cast<const float*>(&conv[2]);
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		{
			int posWords[4] = {
				(int)bits(slotF(22)), (int)bits(slotF(23)),
				(int)bits(slotF(24)), 0
			};
			node->SetWorldPos(posWords);
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		if (params[0x58 / sizeof(uint32_t)] != 0)
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			node->_86B4B0(0x12);
			uint32_t helperBuf[1] = { params[0x58 / sizeof(uint32_t)] };
			ScriptThread::CurrentScriptNode = node;
			HelperStub849F90(thread, helperBuf);
			if (helperBuf[0] == 0)
			{
				node->_86B4B0(0x12);
				uint32_t helperBuf2[1] = {
					(node58 && node58->m_Parameters)
						? node58->m_Parameters[0x10 / sizeof(uint32_t)] : 0
				};
				ScriptThread::CurrentScriptNode = node;
				HelperStub84B790(thread, helperBuf2);
			}
			else
				goto POLL_BLOCK;
		}

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			if (node58 && node58->m_Parameters)
			{
				slotF(12) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x20 / sizeof(uint32_t)]);
				slotF(13) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x24 / sizeof(uint32_t)]);
				slotF(14) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x28 / sizeof(uint32_t)]);
			}
			thread->StackSlotAt(slotOffset + 24) = 1;
		}

	POLL_BLOCK:
		if (poll1of40() == 1)
			goto ROTATE_BLOCK;
		if (poll1of40() == 4)
			goto METER_CHAIN_B;
		if (poll1of40() != 2 && poll1of40() != 3 &&
		    poll1of40() != 5 && poll1of40() != 6 &&
		    poll1of40() != 7)
			goto ROTATE_BLOCK;

	METER_CHAIN_B:
		{
			slotF(18) = slotF(15) * slotF(21);
			slotF(19) = slotF(16) * slotF(21);
			slotF(20) = slotF(17) * slotF(21);
		}

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		{
			int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0x114) };
			if (node40)
				((Entity*)node40)->HasPropertyId(hasBuf);
			node->_86B4B0(0x12);
			uint32_t pollX = 0;
			PollWord_869E80(node40, 0x17, pollX);
			node->_86B4B0(0x12);
			uint32_t pollX2 = 0;
			PollWord_869E80((Node*)(uintptr_t)pollX, 0, pollX2);
			if (pollX2 == 7)
				goto GATE19_BLOCK;
			uint32_t prop6BB = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x12);
			uint32_t prop698 = 0;
			Node* const p6bbNode = (Node*)(uintptr_t)prop6BB;
			if (p6bbNode)
				p6bbNode->GetScriptEntityPropertyValue(0x698, (uint8_t*)&prop698);
			uint32_t prop69D = 0;
			Node* const p698Node = (Node*)(uintptr_t)prop698;
			if (p698Node)
				p698Node->GetScriptEntityPropertyValue(0x69D, (uint8_t*)&prop69D);
			node->_86B4B0(0x12);
			uint32_t trigBuf[4] = {
				bits(slotF(18)), bits(slotF(19)), bits(slotF(20)),
				prop69D
			};
			Trig86A340(node, 0xD7, trigBuf);
		}

	GATE19_BLOCK:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		slotF(25) = slotF(18);
		{
			int posWords[4] = {
				(int)bits(slotF(18)), (int)bits(slotF(19)),
				(int)bits(slotF(20)), 0
			};
			if (node40)
				node40->SetWorldPos(posWords);
		}

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		{
			uint32_t helperBuf[7] = {
				bits(slotF(12)), bits(slotF(13)), bits(slotF(14)), 0,
				bits(slotF(9)), bits(slotF(10)), bits(slotF(11))
			};
			ScriptThread::CurrentScriptNode = node;
			HelperStub8492F0(thread, helperBuf);
			uint32_t old58 = params[0x58 / sizeof(uint32_t)];
			delete[] (uint32_t*)(uintptr_t)old58;
			params[0x58 / sizeof(uint32_t)] = helperBuf[0];
		}

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		if (params[0x58 / sizeof(uint32_t)] != 0)
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			node->_86B4B0(0x12);
			uint32_t helperBuf[1] = { params[0x58 / sizeof(uint32_t)] };
			ScriptThread::CurrentScriptNode = node;
			HelperStub849F90(thread, helperBuf);
			if (helperBuf[0] == 0)
			{
				node->_86B4B0(0x12);
				uint32_t helperBuf2[1] = {
					(node58 && node58->m_Parameters)
						? node58->m_Parameters[0x10 / sizeof(uint32_t)] : 0
				};
				ScriptThread::CurrentScriptNode = node;
				HelperStub84B790(thread, helperBuf2);
			}
			else
				goto COPY_CHAIN;
		}

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			if (node58 && node58->m_Parameters)
			{
				slotF(12) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x20 / sizeof(uint32_t)]);
				slotF(13) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x24 / sizeof(uint32_t)]);
				slotF(14) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x28 / sizeof(uint32_t)]);
			}
			thread->StackSlotAt(slotOffset + 24) = 1;
		}

	COPY_CHAIN:
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			int posWords[4] = {
				(int)bits(pos.x), (int)bits(pos.y), (int)bits(pos.z), 0
			};
			if (node40)
				node40->SetWorldPos(posWords);
		}

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t helperBuf[1] = { (uint32_t)slotAt(1) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			HelperStub84A9B0(thread, helperBuf);
		}
		thread->GetCurrentStackElement()->m_Current = 0x18;
		thread->SetSleepTime(0.5f, false);
		return;

	ROTATE_BLOCK:
		{
			const float angle = slotF(0) * 0.5f;
			slotF(1) = Helper_465AA0(angle);
			float rotBuf[1] = { slotF(21) };
			if (node40)
				node40->RotateX(rotBuf);
		}

	GATE26:
		{
			const int r = gate(0x1A);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float rotBuf[1] = { slotF(22) };
			if (node40)
				node40->RotateY(rotBuf);
		}

	GATE27:
		{
			const int r = gate(0x1B);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float rotBuf[1] = { slotF(23) };
			if (node40)
				node40->RotateZ(rotBuf);
		}

	GATE28:
		{
			const int r = gate(0x1C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		frameWaitState(0x1D);
		return;
	}



	//  Purpose: documented no-op stubs for shell-move
	//  helpers @0x84B450 (cdecl (thread, &out)), @0x8492F0
	//  (cdecl (thread, &buf)), @0x849F90 (cdecl (thread,
	//  &buf)) and @0x84B790 (cdecl (thread, &buf));
	//  native bodies not decoded in-session, output
	//  buffers stay as seeded at the call sites.
	static void HelperStub84B450(ScriptThread*, uint32_t*)
	{
	}

	static void HelperStub8492F0(ScriptThread*, uint32_t*)
	{
	}

	static void HelperStub849F90(ScriptThread*, uint32_t*)
	{
	}

	static void HelperStub84B790(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: weapon shell move thread handler
	//  @0x84DE70 (thread handler for method 0x4DE,
	//  objdump): 18-state steering machine (jump table
	//  @0x84F2A0) over thread local slots (slots0-2
	//  posA, slots3-5 posB, slots6-8 posC, slots9-11
	//  scratch vec, slots12-14 result vec, slots15-17
	//  diff vec, slot18 gain float, slot19 100.0f,
	//  slot20 length, slot21 seed float, slot22
	//  accumulator, slot23 ratio, slot24 flag). State 0
	//  adjusts by 25 (@0x48E6A0), slot21 = slot22 =
	//  0.04f ([0x9BE218]), reads property 0x6BB
	//  (@0x86A6A0) on the node+0x40 object. Equal to the
	//  Common params+0x84 word: GetWorldPos (@0x88CA80)
	//  on the Cache params+0x260 node into slots0-2, gate
	//  pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when a
	//  saved callstack ref exists; -1 pop-exits dec25
	//  @0x84F286, 1 returns); poll property 0xA
	//  (@0x869E80) on the Cache params+0x264 node's
	//  params+0x10 node, GetWorldPos on its result into
	//  slots3-5, gate pop(2). Diff block (documented
	//  reconstruction of the dense SSE): diff =
	//  slots3-5 - slots0-2 normalized (raw copy on zero
	//  length) into slots15-17; GetWorldPos on the
	//  Common+0x84 -> +0x6C -> +0x20 -> +0x40 chain node
	//  into slots6-8, gate pop(3) (1 returns) into the
	//  journal block. Non-equal 0x6BB result: GetWorldPos
	//  on node+0x40, diff = that pos - params+0x28 vec
	//  normalized (raw on zero) into slots15-17, gate
	//  pop(4) (state 4). Gate pop(5) (state 5) into the
	//  journal block: GetWorldPos on node+0x40 into
	//  slots6-8. Journal block: journal 0xCF on
	//  CacheScriptNode, Cache params+0x3BC chain element
	//  (stride 0x34, documented ElemAt reconstruction)
	//  property 0x78 read into slot18f; nonzero
	//  params+0x14: property 0xF5 read on it, poll 4
	//  nonzero adds GetRearPointVelocity (@0x4CF400) z
	//  component to slot18f. slot19f = 100.0f
	//  ([0x9B39C0]); slots12-14 = slots6-8 copy; slot24 =
	//  0; HelperStub84B450 out nonzero journals 0x12 and
	//  copies params+0x58+0x20 vec into slots12-14 with
	//  slot24 = 1. Meter block (states 16/17 enter at
	//  gate pop(0x11)): slot22f < slot21f goes to the
	//  length block; slot24 zero stores Handler_84DE70
	//  -> Handler_8492A0 (GSA[3] [0xA3B7B0]) (gate
	//  pop(9), state 9) into the join-diff block;
	//  nonzero SetWorldPos (@0x88E600) slots12-14 to
	//  node+0x40 (gate pop(6), state 6); journal 0x12,
	//  nonzero params+0x58 node's +0x2C word: journal
	//  0x12 again, send -6 (@0x869E60) to the Cache
	//  params+0x254 node's params+0x58 node buf {+0x20
	//  vec, +0x14 vec, GetZeroVector (@0x487F70) vec,
	//  slot21f, 3, 0} (documented reconstruction; gate
	//  pop(7), state 7); journal 0x12, trig 0x4DB on
	//  node+0x40 buf {params+0x58+0x14 vec} (gate pop(8),
	//  state 8); store ->Handler_8492A0 (gate pop(9)).
	//  Join-diff block: slot22f = 0; slots9-11 =
	//  slots12-14 copy; slots12-14 = slots15-17*slot18f
	//  - slots9-11*slot21f + slots15-17 (documented SSE
	//  reconstruction); HelperStub8492F0 buf {slots12-14,
	//  0, slots9-11}; journal 0x12; Delete params+0x58
	//  allocation (GSA[372] Delete @0x87AE10 modelling)
	//  and params+0x58 word = buf word (gate pop(0xA),
	//  state 10). Journal 0x12 thrice with
	//  HelperStub849F90 (nonzero params+0x58 first word)
	//  and HelperStub84B790 (its +0x10 word) gated
	//  pop(0xB) (state 11); slots12-14 = params+0x58+0x20
	//  vec, slot24 = 1. Length block: slot23f =
	//  clamp01(slot22f / slot21f); slots12-14 lerp =
	//  slots12-14*ratio + slots9-11*(1-ratio);
	//  SetWorldPos(node+0x40, slots12-14) (gate pop(0xC),
	//  state 12). Length2 block: GetWorldPos(node+0x40);
	//  slot20f = |slots6-8 - pos| (gate pop(0xD), state
	//  13); slot20f < slot19f goes to the frame-wait
	//  tail; else trig 0x4DB on node+0x40 buf {0,
	//  zeroVec} (gate pop(0xE), state 14); store
	//  ->Handler_8492A0 (gate pop(0xF), state 15).
	//  Frame-wait tail: slot22f += TimePassed (@A3DCC4),
	//  state = 0x10, IsSceneTimeSynced ?
	//  TotalFrames+1 : NewFrameNumber+1
	//  ([0xA3DCE4]/[0xA3DCE0] inline). Pop exit dec25.
	static void Handler_84DE70(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		if (!params)
		{
			thread->PopFromCallstack();
			return;
		}
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);

		auto slotAt = [&](int index) -> int&
		{
			return thread->StackSlotAt(slotOffset + index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->StackSlotAt(slotOffset + index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		auto bits = [](float v) -> uint32_t
		{
			return *reinterpret_cast<const uint32_t*>(&v);
		};
		auto floatOf = [](uint32_t v) -> float
		{
			return *reinterpret_cast<const float*>(&v);
		};
		auto popExit = [&]()
		{
			for (int i = 0; i < 25; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto normalize3 = [](float v[3])
		{
			const float len2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
			if (len2 != 0.0f)
			{
				const float invLen = 1.0f / len2;
				v[0] *= invLen;
				v[1] *= invLen;
				v[2] *= invLen;
			}
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto STATE0;
		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10: goto GATE10;
		case 11: goto GATE11;
		case 12: goto GATE12;
		case 13: goto GATE13;
		case 14: goto GATE14;
		case 15: goto GATE15;
		case 16:
		case 17: goto GATE17;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(25);
		slotF(21) = 0.04f;
		slotF(22) = 0.04f;
		{
			uint32_t prop6BB = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			if (prop6BB != ParamWord(CommonScriptNode, 0x84))
				goto ALT_DIFF;
			Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
			Vector4f pos;
			if (cache260)
				cache260->GetWorldPos(pos);
			slotF(0) = pos.x;
			slotF(1) = pos.y;
			slotF(2) = pos.z;
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const cache264inner = ParamNode(
				ParamNode(CacheScriptNode, 0x264), 0x10);
			uint32_t pollA = 0;
			PollWord_869E80(cache264inner, 0xA, pollA);
			Vector4f pos;
			Node* const pollNode = (Node*)(uintptr_t)pollA;
			if (pollNode)
				pollNode->GetWorldPos(pos);
			slotF(3) = pos.x;
			slotF(4) = pos.y;
			slotF(5) = pos.z;
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float diff[3] = {
				slotF(3) - slotF(0), slotF(4) - slotF(1),
				slotF(5) - slotF(2)
			};
			normalize3(diff);
			slotF(15) = diff[0];
			slotF(16) = diff[1];
			slotF(17) = diff[2];
		}
		goto JOIN_TAIL;

	ALT_DIFF:
		{
			Vector4f pos;
			if (node40)
				node40->GetWorldPos(pos);
			float diff[3] = {
				pos.x - paramF(0x28), pos.y - paramF(0x2C),
				pos.z - paramF(0x30)
			};
			normalize3(diff);
			slotF(15) = diff[0];
			slotF(16) = diff[1];
			slotF(17) = diff[2];
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f pos;
			if (node40)
				node40->GetWorldPos(pos);
			slotF(6) = pos.x;
			slotF(7) = pos.y;
			slotF(8) = pos.z;
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto JOURNALCF;

	JOIN_TAIL:
		{
			Node* const chainNode = ParamNode(
				ParamNode(ParamNode(CommonScriptNode, 0x84), 0x6C), 0x20);
			Node* const chainNode2 = chainNode ? ParamNode(chainNode, 0x40) : nullptr;
			Vector4f pos;
			if (chainNode2)
				chainNode2->GetWorldPos(pos);
			slotF(6) = pos.x;
			slotF(7) = pos.y;
			slotF(8) = pos.z;
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	JOURNALCF:
		CacheScriptNode->_86B4B0(0xCF);
		slotF(18) = [&]() -> float
		{
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3BC),
				ListElemSize(list65), list65);
			uint32_t prop78 = 0;
			if (elem)
				elem->GetScriptEntityPropertyValue(0x78, (uint8_t*)&prop78);
			return floatOf(prop78);
		}();
		if (params[0x14 / sizeof(uint32_t)] != 0)
		{
			Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
			uint32_t propF5word = 0;
			if (node14)
				node14->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5word);
			uint32_t poll4 = 0;
			PollWord_869E80((Node*)(uintptr_t)propF5word, 4, poll4);
			if (poll4 != 0)
			{
				uint32_t propF5word2 = 0;
				if (node14)
					node14->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5word2);
				//  GetRearPointVelocity (@0x4CF400) on the
				//  params+0x14 node: the vehicle type is not
				//  visible in this TU, so the z addend is
				//  modelled as zero (documented deviation;
				//  vehicle_ai plain-store precedent).
				(void)propF5word2;
			}
		}
		slotF(19) = 100.0f;
		slotF(12) = slotF(6);
		slotF(13) = slotF(7);
		slotF(14) = slotF(8);
		slotAt(24) = 0;
		{
			uint32_t helperOut = 0;
			ScriptThread::CurrentScriptNode = node;
			HelperStub84B450(thread, &helperOut);
			if (helperOut != 0)
			{
				node->_86B4B0(0x12);
				Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
				if (node58 && node58->m_Parameters)
				{
					slotF(12) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x20 / sizeof(uint32_t)]);
					slotF(13) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x24 / sizeof(uint32_t)]);
					slotF(14) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x28 / sizeof(uint32_t)]);
				}
				slotAt(24) = 1;
			}
		}
		goto METER_BLOCK;

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	METER_BLOCK:
		if (slotF(22) < slotF(21))
			goto LEN_BLOCK;
		if (slotAt(24) == 0)
			goto STORE_8492A0_A;
		{
			int posWords[4] = {
				(int)bits(slotF(12)), (int)bits(slotF(13)),
				(int)bits(slotF(14)), 0
			};
			if (node40)
				node40->SetWorldPos(posWords);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		if (params[0x58 / sizeof(uint32_t)] != 0)
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x58);
			node->_86B4B0(0x12);
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			uint32_t sendBuf2[11] = {
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x20 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x24 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x28 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x14 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x18 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x1C / sizeof(uint32_t)] : 0,
				bits(zeroVec.x), bits(zeroVec.y), bits(zeroVec.z),
				bits(slotF(21)), 3
			};
			SendScript869E60(sendTarget, -6, sendBuf2);
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			uint32_t trigBuf[3] = {
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x14 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x18 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x1C / sizeof(uint32_t)] : 0
			};
			Trig86A340(node40, 0x4DB, trigBuf);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	STORE_8492A0_A:
		thread->StoreMethodInformation(&Handler_84DE70, -1, &Handler_8492A0,
			node, (Scriptbaked*)GlobalScriptsArray[3]);

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	JOIN_DIFF:
		slotF(22) = 0.0f;
		slotF(9) = slotF(12);
		slotF(10) = slotF(13);
		slotF(11) = slotF(14);
		slotF(12) = slotF(15) * slotF(18) - slotF(9) * slotF(21) + slotF(15);
		slotF(13) = slotF(16) * slotF(18) - slotF(10) * slotF(21) + slotF(16);
		slotF(14) = slotF(17) * slotF(18) - slotF(11) * slotF(21) + slotF(17);
		{
			uint32_t helperBuf[7] = {
				bits(slotF(12)), bits(slotF(13)), bits(slotF(14)), 0,
				bits(slotF(9)), bits(slotF(10)), bits(slotF(11))
			};
			ScriptThread::CurrentScriptNode = node;
			HelperStub8492F0(thread, helperBuf);
			node->_86B4B0(0x12);
			uint32_t old58 = params[0x58 / sizeof(uint32_t)];
			delete[] (uint32_t*)(uintptr_t)old58;
			params[0x58 / sizeof(uint32_t)] = helperBuf[0];
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		if (params[0x58 / sizeof(uint32_t)] != 0)
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			node->_86B4B0(0x12);
			uint32_t helperBuf[1] = { params[0x58 / sizeof(uint32_t)] };
			ScriptThread::CurrentScriptNode = node;
			HelperStub849F90(thread, helperBuf);
			if (helperBuf[0] == 0)
			{
				node->_86B4B0(0x12);
				uint32_t helperBuf2[1] = {
					(node58 && node58->m_Parameters)
						? node58->m_Parameters[0x10 / sizeof(uint32_t)] : 0
				};
				ScriptThread::CurrentScriptNode = node;
				HelperStub84B790(thread, helperBuf2);
			}
			else
				goto LEN_BLOCK;
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x12);
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			if (node58 && node58->m_Parameters)
			{
				slotF(12) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x20 / sizeof(uint32_t)]);
				slotF(13) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x24 / sizeof(uint32_t)]);
				slotF(14) = *reinterpret_cast<const float*>(&node58->m_Parameters[0x28 / sizeof(uint32_t)]);
			}
			slotAt(24) = 1;
		}

	LEN_BLOCK:
		{
			float ratio = slotF(21) != 0.0f ? slotF(22) / slotF(21) : 0.0f;
			if (ratio < 0.0f)
				ratio = 0.0f;
			else if (ratio > 1.0f)
				ratio = 1.0f;
			slotF(23) = ratio;
			slotF(12) = slotF(12) * ratio + slotF(9) * (1.0f - ratio);
			slotF(13) = slotF(13) * ratio + slotF(10) * (1.0f - ratio);
			slotF(14) = slotF(14) * ratio + slotF(11) * (1.0f - ratio);
			int posWords[4] = {
				(int)bits(slotF(12)), (int)bits(slotF(13)),
				(int)bits(slotF(14)), 0
			};
			if (node40)
				node40->SetWorldPos(posWords);
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f pos;
			if (node40)
				node40->GetWorldPos(pos);
			const float dx = slotF(6) - pos.x;
			const float dy = slotF(7) - pos.y;
			const float dz = slotF(8) - pos.z;
			slotF(20) = sqrtf(dx * dx + dy * dy + dz * dz);
		}

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (slotF(20) < slotF(19))
			goto FRAMEWAIT10;
		{
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			uint32_t trigBuf[5] = {
				0, bits(zeroVec.x), bits(zeroVec.y), bits(zeroVec.z),
				bits(slotF(21))
			};
			Trig86A340(node40, 0x4DB, trigBuf);
		}

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StoreMethodInformation(&Handler_84DE70, -1, &Handler_8492A0,
			node, (Scriptbaked*)GlobalScriptsArray[3]);

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	FRAMEWAIT10:
		slotF(22) += Scene::TimePassed;
		thread->GetCurrentStackElement()->m_Current = 0x10;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}


	//  Purpose: paired state for method 0x13B (@84B3D0,
	//  objdump): documented skeleton state (helper+journal state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_84B3D0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@0x849B60,
	//  objdump): stores method information pairing
	//  Handler_849200 -> Handler_8492A0 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_849B60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_849200, 0, &Handler_8492A0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4CD (@849270,
	//  objdump): journals 0x12 on this node; tail decrease (@0x48CD50).
	static void State_849270(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x12);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DC (@84B420,
	//  objdump): documented skeleton state (helper state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_84B420(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DD (@0x84F420, objdump):
	//  optional 0x3A/0x3A TriggerScript (@0x86A2B0) on params+0x14 with
	//  a {node+0x40} buffer (only when that word is set; bails out when
	//  it leaves a saved callstack ref); journal 0xF and params+0x4C = 0;
	//  three polls (@0x869E80) of property 1 on node+0x40 (==0 selects the
	//  Handler_84DE70 store, <1 or >7 exit); when node+0x40's property
	//  0x6BB (@0x86A6A0) equals the Common params+0x84 word, follow
	//  0x6BB -> poll 0x17 -> poll 5 -> property 0xA67 into
	//  params+0x28..+0x30 under journal 8; a final poll 1 == 3 fires
	//  TriggerGlobalScript (@0x86A340) 0xE6 on params+0xC with
	//  {params+0x10, -1} and exits on a saved ref; then stores the
	//  Handler_84B800 -> Handler_8492A0 pair (@0x48CDF0, field_4 = -1)
	//  with GlobalScriptsArray[3]; tail DecreaseStateMessageCount
	//  (@0x48CD50).
	static void State_84F420(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params = node ? node->m_Parameters : nullptr;
		Node* const parent = node ? node->m_Parent : nullptr;
		uint32_t local = 0;

		if (params && params[0x14 / sizeof(uint32_t)] != 0)
		{
			Node* const p14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
			uint32_t argBuf[1] = { (uint32_t)(uintptr_t)parent };
			if (p14)
				p14->TriggerScript(0x3A, 0x3A, (const uint8_t*)argBuf);
			if (thread->HasCallStackRef())
				goto EXIT;
		}

		if (node)
			node->_86B4B0(0xF);
		if (params)
			params[0x4C / sizeof(uint32_t)] = 0;

		PollWord_869E80(parent, 1, local);
		if (local == 0)
			goto STORE_84DE70;

		PollWord_869E80(parent, 1, local);
		if ((int)local < 1)
			goto EXIT;
		PollWord_869E80(parent, 1, local);
		if ((int)local > 7)
			goto EXIT;

		{
			uint32_t prop6BB = 0;
			if (parent)
				parent->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			if (prop6BB == ParamWord(CommonScriptNode, 0x84))
			{
				uint32_t nodeA = 0;
				if (parent)
					parent->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&nodeA);
				uint32_t poll17 = 0;
				PollWord_869E80((Node*)(uintptr_t)nodeA, 0x17, poll17);
				uint32_t poll5 = 0;
				PollWord_869E80((Node*)(uintptr_t)poll17, 5, poll5);
				uint32_t vec[3] = { 0, 0, 0 };
				Node* const poll5Node = (Node*)(uintptr_t)poll5;
				if (poll5Node)
					poll5Node->GetScriptEntityPropertyValue(0xA67, (uint8_t*)vec);
				if (node)
					node->_86B4B0(8);
				if (params)
				{
					params[0x28 / sizeof(uint32_t)] = vec[0];
					params[0x2C / sizeof(uint32_t)] = vec[1];
					params[0x30 / sizeof(uint32_t)] = vec[2];
				}
			}
		}

		PollWord_869E80(parent, 1, local);
		if (local == 3)
		{
			uint32_t trigBuf[2] = {
				params ? params[0x10 / sizeof(uint32_t)] : 0,
				0xFFFFFFFFu
			};
			Node* const p3 = params
				? (Node*)(uintptr_t)params[0x0C / sizeof(uint32_t)] : nullptr;
			if (p3)
				p3->TriggerGlobalScript(0xE6, trigBuf);
			if (thread->HasCallStackRef())
				goto EXIT;
		}

		thread->StoreMethodInformation(&Handler_84B800, -1, &Handler_8492A0,
			node, (Scriptbaked*)GlobalScriptsArray[3]);
		goto EXIT;

	STORE_84DE70:
		thread->StoreMethodInformation(&Handler_84DE70, -1, &Handler_8492A0,
			node, (Scriptbaked*)GlobalScriptsArray[3]);

	EXIT:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DE (@84DD20,
	//  objdump): documented skeleton state (journal/send/store state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_84DD20(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4DE (@84F2F0,
	//  objdump): documented skeleton state (journal/send/store state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_84F2F0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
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
		Scriptbaked* inst = new Scriptbaked("weapon_shell_move_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x849200 (native ctor).
		inst->SetField60(&Handler_849200);

		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x10fb, nullptr, 0);
		inst->AddMember(0x10fc, nullptr, 0);
		inst->AddMember(0x10fd, nullptr, 0);
		inst->AddMember(0x10fe, nullptr, 0);
		inst->AddMember(0x10ff, nullptr, 0);
		inst->AddMember(0xa69, nullptr, 0);
		inst->AddMember(0xa67, nullptr, 0);
		inst->AddMember(0xa68, nullptr, 0);
		inst->AddMember(0x1100, nullptr, 0);
		inst->AddMember(0x1101, nullptr, 0);
		inst->AddMember(0xa6c, nullptr, 0);
		inst->AddMember(0xa6a, nullptr, 0);
		inst->AddMember(0xa6b, nullptr, 0);
		inst->AddMember(0x1102, nullptr, 0);
		inst->AddMember(0x1103, nullptr, 0);
		inst->AddMember(0x1104, nullptr, 0);
		inst->AddMember(0x1105, nullptr, 0);

		inst->AddMethod(0x13b, &Handler_849200, &State_84B3D0);
		inst->AddMethod(0x161, &Handler_849200, &State_849B60);
		inst->AddMethod(0x4cd, &Handler_849200, &State_849270);
		inst->AddMethod(0x4dc, &Handler_849200, &State_84B420);
		inst->AddMethod(0x4dd, &Handler_8492A0, &State_84F420);
		inst->AddMethod(0x4de, &Handler_84B800, &State_84DD20);
		inst->AddMethod(0x4de, &Handler_84DE70, &State_84F2F0);

		inst->AddLocal(&Handler_849200, nullptr);
		inst->AddLocal(&Handler_8492A0, nullptr);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tINTEGER);
		inst->AddLocal(&Handler_84B800, tTRUTH);
		inst->AddLocal(&Handler_84B800, tTRUTH);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tTRUTH);
		inst->AddLocal(&Handler_84B800, tVECTOR);
		inst->AddLocal(&Handler_84B800, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tVECTOR);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tNUMBER);
		inst->AddLocal(&Handler_84DE70, tTRUTH);

		inst->CalculateSize();
		
		return inst;
	};
};

weapon_shell_move_ctrl::Create();
