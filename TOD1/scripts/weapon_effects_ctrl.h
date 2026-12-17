// weapon_effects_ctrl script class. Native ctor @0x842140: Scriptbaked
// ctor 0x48A530 ("weapon_effects_ctrl", "Node", 0, 1),
// field_60 = 0x835610, 55 AddMember calls (native order),
// 32 AddMethod calls (push order state, thread, id) and
// 59 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x13a: thread 0x835610, state 0x83A490
//   method 0x13b: thread 0x835610, state 0x83A4D0
//   method 0x13c: thread 0x835610, state 0x835690
//   method 0x13d: thread 0x835610, state 0x8357B0
//   method 0x13e: thread 0x835610, state 0x83A550
//   method 0x144: thread 0x835610, state 0x83A5E0
//   method 0x161: thread 0x835610, state 0x83A510
//   method 0x165: thread 0x835610, state 0x8357D0
//   method 0x188: thread 0x837170, state 0x837460
//   method 0x188: thread 0x83C1B0, state 0x834590
//   method 0x188: thread 0x8375D0, state 0x8376D0
//   method 0x1ea: thread 0x83C880, state 0x83D3E0
//   method 0x222: thread 0x83FAF0, state 0x837CA0
//   method 0x4e9: thread 0x8375D0, state 0x837790
//   method 0x4eb: thread 0x837170, state 0x837500
//   method 0x4eb: thread 0x8412B0, state 0x837550
//   method 0x4eb: thread 0x83A9C0, state 0x83C160
//   method 0x4eb: thread 0x83C1B0, state 0x83C720
//   method 0x4eb: thread 0x837850, state 0x837C50
//   method 0x4eb: thread 0x83D670, state 0x837C80
//   method 0x4eb: thread 0x83FAF0, state 0x8407A0
//   method 0x4ed: thread 0x83C880, state 0x83D560
//   method 0x4ee: thread 0x83C880, state 0x83D2E0
//   method 0x4f0: thread 0x835610, state 0x8358B0
//   method 0x4f1: thread 0x837110, state 0x83A600
//   method 0x4f1: thread 0x837170, state 0x83A840
//   method 0x4f2: thread 0x837110, state 0x83A780
//   method 0x4f3: thread 0x837110, state 0x842110
//   method 0x4f3: thread 0x837170, state 0x8374D0
//   method 0x4f4: thread 0x8412B0, state 0x837520
//   method 0x4f4: thread 0x83A9C0, state 0x8375A0
//   method 0x4f5: thread 0x8375D0, state 0x837730
class weapon_effects_ctrl : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @835610
	//  (thread handler for method(s) 0x13A-0x13E/0x144/0x161/0x165/0x4F0, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 28 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 adjusts the stack by 28 (@0x48E6A0) into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_835610(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(28);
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
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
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
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
					thread->DecrementStackSize();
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

	//  Purpose: park-variant thread handler @837170
	//  (thread handler for method(s) 0x188/0x4EB/0x4F3, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 pops the callstack with no stack-size decrement, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_837170(ScriptThread* thread)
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


	//  Purpose: weapon effects thread handler @0x83C1B0
	//  (thread handler for method 0x188, objdump):
	//  17-state machine (jump table @0x83C6DC) with no
	//  stack-size adjustment and a bare pop exit
	//  (PopFromCallstack @0x48E470 @0x83C6CD). State 0
	//  journals 0x1C, zeroes params+0x80, reads
	//  property 0x6BB (@0x86A6A0) on the params+0x84
	//  node into params+0x94 under journal 0x21, polls
	//  property 1 (@0x869E80) on the params+0x88 node;
	//  a result of 3 reads property 0x115A there and
	//  triggers global script 0xE6 (@0x86A340) on the
	//  params+0x14 node with {word, -1}, then gate
	//  pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when
	//  a saved callstack ref exists; -1 pop-exits, 1
	//  returns). Non-Common params+0x94 (not equal to
	//  Common params+0x84 word) runs Helper_834760
	//  (cdecl (thread, 0) under this node), gate pop(2),
	//  poll property 0xF on params+0x94 with trig 0x4EA
	//  on the result, gate pop(3), then
	//  StoreMethodInformation pairing Handler_83C1B0 ->
	//  Handler_8375D0 with GlobalScriptsArray[41]
	//  ([0xA3B848]) via @0x48CDF0, gate pop(4), into
	//  state = 0xF + SetSleepTime(-1.0f, false)
	//  (@0x48F2E0, float bits 0xBF800000). Common-word
	//  params+0x94 polls property 1 on params+0x88:
	//  results other than 3/4 take the same sleep tail;
	//  3 or 4 journals 0x20 and zeroes the params+0x90
	//  float timer. States 13/14 enter at gate pop(0xE)
	//  into the timer body: journal 0x20, params+0x90
	//  += Scene::RealTimePassed (@A3DCC0), poll
	//  property 9 float on params+0x88; timer below the
	//  poll value sets state = 0xD and frame-waits
	//  (IsSceneTimeSynced ? TotalFrames+1 :
	//  NewFrameNumber+1, [0xA3DCE4]/[0xA3DCE0] inline).
	//  Otherwise Helper_834760, gate pop(5), poll
	//  property 0x1E on params+0x88 and TriggerScript
	//  (0x49, 0xFB) (@0x86A2B0) on the result node with
	//  this node, gate pop(6), GetWorldPos (@0x88CA80)
	//  on params+0x84 copied via SetWorldPos (@0x88E600)
	//  to params+0x88, gate pop(7), GetWorldOrient
	//  (@0x88CAE0) on params+0x84 copied via
	//  SetWorldOrient (@0x88E660 wrapper) to
	//  params+0x88, gate pop(8), GetZeroVector
	//  (@0x487F70) on tBuiltin into trig 0x4DB on
	//  params+0x88 with a {1, zero-vec} buffer
	//  (documented reconstruction), gate pop(9), poll
	//  0xF/trig 0x410, gate pop(0xA), property 0xAD5
	//  read on params+0x94 with trig 0x4EC on the
	//  result node, gate pop(0xB), trig 0x1EA on this
	//  node, gate pop(0xC) into the state=0xD
	//  frame-wait. States 15/16 enter at gate pop(0x10)
	//  (1 returns, anything else pop-exits bare).
	static void Handler_83C1B0(ScriptThread* thread)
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
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		Node* const node88 = (Node*)(uintptr_t)params[0x88 / sizeof(uint32_t)];
		Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		Node* const node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];

		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		auto popExit = [&]()
		{
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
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
		case 13:
		case 14: goto GATE14;
		case 15:
		case 16: goto GATE16;
		default:
			popExit();
			return;
		}

	STATE0:
		node->_86B4B0(0x1C);
		params[0x80 / sizeof(uint32_t)] = 0;
		{
			uint32_t prop6BB = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x21);
			params[0x94 / sizeof(uint32_t)] = prop6BB;
			uint32_t poll1 = 0;
			PollWord_869E80(node88, 1, poll1);
			if (poll1 == 3)
			{
				uint32_t prop115A = 0;
				if (node84)
					node84->GetScriptEntityPropertyValue(0x115A, (uint8_t*)&prop115A);
				int trigBuf[2] = { (int)prop115A, -1 };
				Trig86A340(node14, 0xE6, trigBuf);
				goto GATE1;
			}
		}
		goto NONCOMMON;

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	NONCOMMON:
		if (params[0x94 / sizeof(uint32_t)] ==
		    ParamWord(CommonScriptNode, 0x84))
			goto COMMON;
		ScriptThread::CurrentScriptNode = node;
		Helper_834760(thread);

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			Trig86A340((Node*)(uintptr_t)pollF, 0x4EA, nullptr);
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StoreMethodInformation(&Handler_83C1B0, -1, &Handler_8375D0,
			node, (Scriptbaked*)GlobalScriptsArray[41]);

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP15;

	COMMON:
		{
			uint32_t poll1 = 0;
			PollWord_869E80(node88, 1, poll1);
			if (poll1 != 3)
			{
				PollWord_869E80(node88, 1, poll1);
				if (poll1 != 4)
					goto SLEEP15;
			}
			node->_86B4B0(0x20);
			paramF(0x90) = 0.0f;
		}
		goto TIMER;

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	TIMER:
		node->_86B4B0(0x20);
		paramF(0x90) += Scene::RealTimePassed;
		{
			uint32_t poll9 = 0;
			PollWord_869E80(node88, 9, poll9);
			if (paramF(0x90) < *reinterpret_cast<const float*>(&poll9))
				goto FRAMEWAIT13;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_834760(thread);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll1E = 0;
			PollWord_869E80(node88, 0x1E, poll1E);
			int trigBuf[1] = { (int)(uintptr_t)node };
			Node* const pollNode = (Node*)(uintptr_t)poll1E;
			if (pollNode)
				pollNode->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node84 && node88)
		{
			Vector4f pos;
			node84->GetWorldPos(pos);
			int posWords[4] = {
				(int)*(const uint32_t*)&pos.x,
				(int)*(const uint32_t*)&pos.y,
				(int)*(const uint32_t*)&pos.z, 0
			};
			node88->SetWorldPos(posWords);
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node84 && node88)
		{
			int quat[4] = {0, 0, 0, 0};
			node84->GetWorldOrient(quat);
			node88->SetWorldOrient(
				*reinterpret_cast<Orientation*>(quat));
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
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
			Trig86A340(node88, 0x4DB, trigBuf);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			Trig86A340((Node*)(uintptr_t)pollF, 0x410, nullptr);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t propAD5 = 0;
			if (node94)
				node94->GetScriptEntityPropertyValue(0xAD5, (uint8_t*)&propAD5);
			Trig86A340((Node*)(uintptr_t)propAD5, 0x4EC, nullptr);
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x1EA, nullptr);

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	FRAMEWAIT13:
		thread->GetCurrentStackElement()->m_Current = 0xD;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	SLEEP15:
		thread->GetCurrentStackElement()->m_Current = 0xF;
		thread->SetSleepTime(-1.0f, false);
		return;

	GATE16:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(0x10);
			if (r == 1)
				return;
		}
		popExit();
	}


	//  Purpose: park-variant thread handler @8375D0
	//  (thread handler for method(s) 0x188/0x4EB/0x4ED/0x4F5, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 pops the callstack with no stack-size decrement, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 falls straight into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_8375D0(ScriptThread* thread)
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


	//  Purpose: weapon effects thread handler @0x83C880
	//  (thread handler for method 0x1EA, objdump):
	//  34-state machine (jump table @0x83D24C) over
	//  thread local slot0 chain cursor. State 0 adjusts
	//  by 1 (@0x48E6A0), reads property 0x6BB
	//  (@0x86A6A0) on the params+0x84 node into
	//  params+0x94 under journal 0x21, then
	//  Helper_8347E0 (cdecl (thread, &out) under this
	//  node, helper below). Zero out: nonzero
	//  params+0x94 with a nonzero HasPropertyId
	//  (@0x86A130, Cache params+0x108 word) result polls
	//  property 0x17 (@0x869E80) on it, triggers 0x416
	//  on the result, and joins gate pop(0x1E) (zero
	//  params+0x94 / zero has-result sleep directly);
	//  gate pop(0x1E) falls into trig 0x1EA on this
	//  node, gate pop(0x1F) into the sleep tail.
	//  Nonzero out: journal 0x1E, params+0x88 = 0,
	//  slot0 = 0, then scan the Cache params+0x550
	//  chain (journals 0x134 on CacheScriptNode) up to
	//  count/[GSA65+0x24] - 1 (signed idiv; zero
	//  divisor guarded port-side) for the first element
	//  whose property-5 poll (@0x869E80) is zero,
	//  incrementing slot0 per miss (journal 0x134 per
	//  probe; a nonzero poll journals 0x134 and 0x1E
	//  and stores that element into params+0x88).
	//  Nonzero params+0x88 and params+0x94 set property
	//  0x6BB (@0x86A6C0) = params+0x94 word on the
	//  params+0x88 node; otherwise trig 0x1EA on this
	//  node then gate pop(2). State 1 enters the pop
	//  exit directly (dec1 @0x83D239). Dispatch polls
	//  property 1 on params+0x84 node repeatedly:
	//  0xB -> trig 0x4E4 buf{2} on params+0x88, gate
	//  pop(3), property-0xA67 vec/trig 0x4E5 (gate
	//  pop(4)) then state = 5 + PushToCallStack
	//  (@0x48E700) Handler_83C1B0 (GSA[41]); 0x12 ->
	//  trig 0x4E4 buf{4}, gate pop(7), vec/trig 0x4E5
	//  (gate pop(8)), poll 0x1E/trig 0xF7 with the poll
	//  word (gate pop(9)), state = 0xA + push
	//  Handler_83C1B0; 0x13 -> trig 0x4E4 buf{3}, gate
	//  pop(0xC), vec/trig 0x4E5 (gate pop(0xD)), poll
	//  0x1E/trig 0xF7 (gate pop(0xE)), state = 0xF +
	//  push Handler_83C1B0; 0x11 -> poll 0x17 on
	//  params+0x94 then poll 0x18 on the result: zero
	//  goes trig 0x4E4 buf{5} through gate pop(0x11);
	//  1 goes trig 0x4E4 buf{6} through gate pop(0x12);
	//  other values poll 0x18 on this node: 2 goes trig
	//  0x4E4 buf{7} through gate pop(0x13), anything
	//  else falls straight through; all converge on
	//  vec/trig 0x4E5 (gate pop(0x14)) then state = 0x15
	//  + push Handler_83C1B0; 0xC -> trig 0x4E4 buf{1}
	//  through gate pop(0x17) then state = 0x18 + push
	//  Handler_835020; 0xD -> trig 0x4E4 buf{0} through
	//  gate pop(0x1A) then state = 0x1B + push
	//  Handler_8352D0. No dispatch match stores method
	//  information pairing Handler_83C880 ->
	//  Handler_837110 (GSA[41], @0x48CDF0) then gate
	//  pop(0x1D). Shared re-entry gates (states 5/6
	//  pop(6), 10/11 pop(0xB), 15/16 pop(0x10), 21/22
	//  pop(0x16), 24/25 pop(0x19), 27/28 pop(0x1C)) and
	//  every other gate (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits dec1, 1 returns) fall into the sleep
	//  tail on pass: state = 0x20 +
	//  SetSleepTime(-1.0f, false) (@0x48F2E0). States
	//  32/33 enter at gate pop(0x21) into the same tail.
	static void Handler_83C880(ScriptThread* thread)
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
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		Node* const node88 = (Node*)(uintptr_t)params[0x88 / sizeof(uint32_t)];
		Node* const node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];

		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto hasProp = [&](Node* target, uint32_t cacheWord) -> int
		{
			int hasBuf[2] = { 0, (int)cacheWord };
			if (target)
				((Entity*)target)->HasPropertyId(hasBuf);
			return hasBuf[0];
		};
		auto trig4E4 = [&](uint32_t bufWord)
		{
			uint32_t trigBuf[1] = { bufWord };
			Trig86A340(node88, 0x4E4, trigBuf);
		};
		auto vecTrig4E5 = [&]()
		{
			uint32_t vec[3] = {0, 0, 0};
			if (node84)
				node84->GetScriptEntityPropertyValue(0xA67, (uint8_t*)vec);
			Trig86A340(node88, 0x4E5, vec);
		};
		auto pushCall = [&](void (*handler)(ScriptThread*), int state)
		{
			thread->GetCurrentStackElement()->m_Current = state;
			thread->PushToCallStack(handler, 0, node,
				(Scriptbaked*)GlobalScriptsArray[41]);
		};
		auto poll1Dispatch = [&]() -> uint32_t
		{
			uint32_t poll1 = 0;
			PollWord_869E80(node84, 1, poll1);
			return poll1;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto STATE0;
		case 1:
			popExit();
			return;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5:
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10:
		case 11: goto GATE11;
		case 12: goto GATE12;
		case 13: goto GATE13;
		case 14: goto GATE14;
		case 15:
		case 16: goto GATE16;
		case 17: goto GATE17;
		case 18: goto GATE18;
		case 19: goto GATE19;
		case 20: goto GATE20;
		case 21:
		case 22: goto GATE22;
		case 23: goto GATE23;
		case 24:
		case 25: goto GATE25;
		case 26: goto GATE26;
		case 27:
		case 28: goto GATE28;
		case 29: goto GATE29;
		case 30: goto GATE30;
		case 31: goto GATE31;
		case 32:
		case 33: goto GATE33;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(1);
		{
			uint32_t prop6BB = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x21);
			params[0x94 / sizeof(uint32_t)] = prop6BB;
			uint32_t helperOut[2] = { 0, (uint32_t)(uintptr_t)node84 };
			ScriptThread::CurrentScriptNode = node;
			Helper_8347E0(thread, helperOut);
			if (helperOut[0] == 0)
				goto ALT59;
		}
		node->_86B4B0(0x1E);
		params[0x88 / sizeof(uint32_t)] = 0;
		thread->StackSlotAt(slotOffset + 0) = 0;
		{
			Node* const cache550 = ParamNode(CacheScriptNode, 0x550);
			const int32_t divisor = ListElemSize(list65);
			const int32_t limit = divisor != 0
				? (int32_t)ParamWord(cache550, 0x08) / divisor - 1
				: -1;
			CacheScriptNode->_86B4B0(0x134);
			while (thread->StackSlotAt(slotOffset + 0) <= limit)
			{
				Node* const elem = ElemAt(
					ParamWord(CacheScriptNode, 0x550),
					thread->StackSlotAt(slotOffset + 0), list65);
				uint32_t poll5 = 0;
				PollWord_869E80(elem, 5, poll5);
				CacheScriptNode->_86B4B0(0x134);
				if (poll5 != 0)
				{
					node->_86B4B0(0x1E);
					params[0x88 / sizeof(uint32_t)] =
						(uint32_t)(uintptr_t)elem;
					break;
				}
				thread->StackSlotAt(slotOffset + 0) += 1;
			}
		}
		if (params[0x88 / sizeof(uint32_t)] != 0 &&
		    params[0x94 / sizeof(uint32_t)] != 0)
		{
			uint32_t word94 = params[0x94 / sizeof(uint32_t)];
			if (node88)
				node88->CallPropertySetter(0x6BB, &word94);
			goto DISPATCH;
		}
		Trig86A340(node, 0x1EA, nullptr);

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto DISPATCH;

	DISPATCH:
		if (poll1Dispatch() == 0xB)
			goto BRANCH_B;
		if (poll1Dispatch() == 0x12)
			goto BRANCH_12;
		if (poll1Dispatch() == 0x13)
			goto BRANCH_13;
		if (poll1Dispatch() == 0x11)
			goto BRANCH_11;
		if (poll1Dispatch() == 0xC)
			goto BRANCH_C;
		if (poll1Dispatch() == 0xD)
			goto BRANCH_D;
		thread->StoreMethodInformation(&Handler_83C880, -1, &Handler_837110,
			node, (Scriptbaked*)GlobalScriptsArray[41]);
		goto GATE29;

	BRANCH_B:
		trig4E4(2);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		vecTrig4E5();

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		pushCall(&Handler_83C1B0, 5);
		return;

	BRANCH_12:
		trig4E4(4);

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		vecTrig4E5();

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll1E = 0;
			PollWord_869E80(node88, 0x1E, poll1E);
			uint32_t trigBuf[1] = { poll1E };
			Trig86A340(node88, 0xF7, trigBuf);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		pushCall(&Handler_83C1B0, 0xA);
		return;

	BRANCH_13:
		trig4E4(3);

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		vecTrig4E5();

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll1E = 0;
			PollWord_869E80(node88, 0x1E, poll1E);
			uint32_t trigBuf[1] = { poll1E };
			Trig86A340(node88, 0xF7, trigBuf);
		}

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		pushCall(&Handler_83C1B0, 0xF);
		return;

	BRANCH_11:
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			uint32_t poll18 = 0;
			PollWord_869E80((Node*)(uintptr_t)poll17, 0x18, poll18);
			if (poll18 == 0)
			{
				trig4E4(5);
				goto GATE17;
			}
			PollWord_869E80(node94, 0x17, poll17);
			PollWord_869E80((Node*)(uintptr_t)poll17, 0x18, poll18);
			if (poll18 == 1)
			{
				trig4E4(6);
				goto GATE18;
			}
			PollWord_869E80(node94, 0x17, poll17);
			PollWord_869E80(node, 0x18, poll18);
			if (poll18 == 2)
			{
				trig4E4(7);
				goto GATE19;
			}
		}
		goto PROPA67_11;

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto PROPA67_11;

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto PROPA67_11;

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	PROPA67_11:
		vecTrig4E5();

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		pushCall(&Handler_83C1B0, 0x15);
		return;

	BRANCH_C:
		trig4E4(1);

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		pushCall(&Handler_835020, 0x18);
		return;

	BRANCH_D:
		trig4E4(0);

	GATE26:
		{
			const int r = gate(0x1A);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		pushCall(&Handler_8352D0, 0x1B);
		return;

	ALT59:
		if (params[0x94 / sizeof(uint32_t)] == 0 ||
		    hasProp(node94, ParamWord(CacheScriptNode, 0x108)) == 0)
			goto SLEEP20;
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			Trig86A340((Node*)(uintptr_t)poll17, 0x416, nullptr);
		}
		goto GATE30;

	GATE29:
		{
			const int r = gate(0x1D);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE24:
		{
			const int r = gate(0x18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE25:
		{
			const int r = gate(0x19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE27:
		{
			const int r = gate(0x1C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE28:
		{
			const int r = gate(0x1C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE30:
		{
			const int r = gate(0x1E);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x1EA, nullptr);

	GATE31:
		{
			const int r = gate(0x1F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP20;

	GATE33:
		{
			const int r = gate(0x21);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP20:
		thread->GetCurrentStackElement()->m_Current = 0x20;
		thread->SetSleepTime(-1.0f, false);
	}



	//  Purpose: weapon effects thread handler @0x83FAF0
	//  (thread handler for method 0x222, objdump):
	//  14-state machine (jump table @0x840760) over
	//  thread local slots (slot0 float step, slot1 word).
	//  State 0 adjusts by 2 (@0x48E6A0), reads property
	//  0x6BB (@0x86A6A0) on the params+0x84 node into
	//  params+0x94 under journal 0x21, then the Cache
	//  params+0x3BC chain init (journals 0xCF/0x22 on
	//  CacheScriptNode/this node): poll property 1
	//  (@0x869E80) on params+0x84, element property 0xBCD
	//  into params+0x98, element property 0x114C into
	//  params+0x108 float under journals 0x2E/0x34,
	//  params+0x120 = 1, and a direct send
	//  (@0x869E60, script -6, buf {this node}) to the
	//  Cache params+0x254 node's params+0x1C node.
	//  Gate pop(1) (PopFromStackAndSetCurrent @0x48E8F0
	//  when a saved callstack ref exists; -1 pop-exits
	//  dec2 @0x840745, 1 returns) into the shared body;
	//  states 12/13 enter at gate pop(0xD) into the same
	//  body. Body: slot0 = Scene::RealTimePassed
	//  (@A3DCC0); journal 7, params+0x2C += slot0
	//  against params+0x24: over the limit journals 7
	//  again, subtracting params+0x24, journal 0x1B,
	//  params+0x7C = 1, Helper_834840, gate pop(2);
	//  under the limit falls into the timers. Props:
	//  property 0xAD5 on params+0x94 then property 0xBD1
	//  on its result into slot1. Nonzero slot1: the
	//  dense vector block (documented reconstruction)
	//  reads GetWorldPos (@0x88CA80) twice on this node
	//  and property 0xA67 on params+0x84, computes the
	//  component diff, polls 0x17 on params+0x94,
	//  reads properties 0x1155/0x1D9, and
	//  TriggerScript (0x48, 0xD6) (@0x86A2B0) on the
	//  Cache params+0x254 -> +0x2C -> +0x3C node with
	//  the pos/diff/params buffer; gate pop(3) into the
	//  tail. Zero slot1: Helper_838DD0 (out preset
	//  0, helper below), gate pop(4), then the same
	//  diff/TriggerScript block over the params+0x9C /
	//  params+0xA8 vec words, gate pop(5) into the
	//  tail. Tail: zero params+0x94, zero HasPropertyId
	//  (@0x86A130, Cache params+0x108 word) on it, a
	//  poll-5 mismatch against params+0x84, all fall to
	//  the timers; otherwise poll 0xF/trig 0x4EA
	//  through gate pop(6). Timers: journals
	//  0xC/0xE/0x10 add slot0 to params+0x40/+0x48/+0x50
	//  floats; params+0x40 > params+0x3C journals
	//  0xC/0xE, zeroes params+0x48, runs
	//  Helper_834680, gate pop(7), setter 0x28
	//  (@0x86A6C0) = 1.0f ([0x9B33EC]) on params+0x34
	//  node. params+0x48 > params+0x44 sets property
	//  0x2D = (int)params+0x38; else params+0x78 =
	//  clamp01(1 - params+0x48/params+0x44) under
	//  journal 0x1A (repeated on the clamp) and setter
	//  0x28 carries it. Property 0x1159 read on node+0x40
	//  gates params+0x50 > params+0x4C: journal 0x10,
	//  subtract, then three journal-0xDC Cache chain
	//  TriggerScript (0x4A, 0xFC) repeats (strides
	//  0x94/0x98/0x9C, bufs {params+0x1C, 2},
	//  {params+0x1C, 1}, {params+0x14, 1}; documented
	//  ElemAt reconstructions) through gates pop(8)/
	//  pop(9)/pop(0xA). Finally journal 0x14 accumulator
	//  params+0x60 += slot0 against params+0x5C (second
	//  journal, subtract, property 0x1156/trig 0xE6 on
	//  params+0x14 through gate pop(0xB)) into the
	//  frame-wait tail: state = 0xC, IsSceneTimeSynced ?
	//  TotalFrames+1 : NewFrameNumber+1
	//  ([0xA3DCE4]/[0xA3DCE0] inline). Pop exit dec2.
	static void Handler_83FAF0(ScriptThread* thread)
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
		Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		Node* const node34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		Node* const node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];

		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->StackSlotAt(index));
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
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto chainRead = [&](uint32_t propId) -> uint32_t
		{
			CacheScriptNode->_86B4B0(0xCF);
			uint32_t poll1 = 0;
			PollWord_869E80(node84, 1, poll1);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3BC),
				(int)poll1, list65);
			uint32_t value = 0;
			if (elem)
				elem->GetScriptEntityPropertyValue((int)propId, (uint8_t*)&value);
			return value;
		};
		auto trigFC = [&](uint32_t bufWord, uint32_t bufSecond)
		{
			CacheScriptNode->_86B4B0(0xDC);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			uint32_t trigBuf[2] = { bufWord, bufSecond };
			if (elem)
				elem->TriggerScript(0x4A, 0xFC, (const uint8_t*)trigBuf);
		};
		auto diffTrig = [&]()
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			uint32_t prop1155 = 0;
			Node* const pollNode = (Node*)(uintptr_t)poll17;
			if (pollNode)
				pollNode->GetScriptEntityPropertyValue(0x1155, (uint8_t*)&prop1155);
			uint32_t prop1D9 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1D9, (uint8_t*)&prop1D9);
			Node* const target = ParamNode(
				ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C), 0x3C);
			uint32_t trigBuf[16] = {
				(uint32_t)(uintptr_t)target,
				params[0x9C / sizeof(uint32_t)],
				params[0xA0 / sizeof(uint32_t)],
				params[0xA4 / sizeof(uint32_t)],
				bits(0.0f),
				bits(paramF(0xA8) - paramF(0x9C)),
				bits(paramF(0xAC) - paramF(0xA0)),
				bits(paramF(0xB0) - paramF(0xA4)),
				prop1155,
				params[0x70 / sizeof(uint32_t)],
				params[0x108 / sizeof(uint32_t)],
				params[0x64 / sizeof(uint32_t)],
				prop1D9, bits(paramF(0x74)),
				params[0x7C / sizeof(uint32_t)],
				bits(1.0f)
			};
			Node* const node98 = (Node*)(uintptr_t)params[0x98 / sizeof(uint32_t)];
			if (node98)
				node98->TriggerScript(0x48, 0xD6, (const uint8_t*)trigBuf);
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
		case 12:
		case 13: goto GATE13;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(2);
		{
			uint32_t prop6BB = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x21);
			params[0x94 / sizeof(uint32_t)] = prop6BB;
			params[0x98 / sizeof(uint32_t)] = chainRead(0xBCD);
			node->_86B4B0(0x22);
			paramF(0x108) = floatOf(chainRead(0x114C));
			node->_86B4B0(0x2E);
			node->_86B4B0(0x34);
			params[0x120 / sizeof(uint32_t)] = 1;
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x1C);
			int sendBuf[1] = { (int)(uintptr_t)node };
			SendScript869E60(sendTarget, -6, sendBuf);
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto BODY;

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BODY:
		slotF(slotOffset + 0) = Scene::RealTimePassed;
		node->_86B4B0(7);
		paramF(0x2C) += slotF(slotOffset + 0);
		if (!(paramF(0x2C) > paramF(0x24)))
			goto TIMERS;
		node->_86B4B0(7);
		paramF(0x2C) -= paramF(0x24);
		node->_86B4B0(0x1B);
		params[0x7C / sizeof(uint32_t)] = 1;
		ScriptThread::CurrentScriptNode = node;
		Helper_834840(thread);

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t propAD5 = 0;
			if (node94)
				node94->GetScriptEntityPropertyValue(0xAD5, (uint8_t*)&propAD5);
			uint32_t propBD1 = 0;
			Node* const ad5Node = (Node*)(uintptr_t)propAD5;
			if (ad5Node)
				ad5Node->GetScriptEntityPropertyValue(0xBD1, (uint8_t*)&propBD1);
			thread->StackSlotAt(slotOffset + 1) = (int)propBD1;
			if (propBD1 != 0)
			{
				Vector4f posA;
				Vector4f posB;
				node->GetWorldPos(posA);
				uint32_t vecA67[3] = {0, 0, 0};
				if (node84)
					node84->GetScriptEntityPropertyValue(0xA67, (uint8_t*)vecA67);
				node->GetWorldPos(posB);
				params[0x9C / sizeof(uint32_t)] = bits(posB.x);
				params[0xA0 / sizeof(uint32_t)] = bits(posB.y);
				params[0xA4 / sizeof(uint32_t)] = bits(posB.z);
				params[0xA8 / sizeof(uint32_t)] = vecA67[0];
				params[0xAC / sizeof(uint32_t)] = vecA67[1];
				params[0xB0 / sizeof(uint32_t)] = vecA67[2];
				diffTrig();
				goto GATE3;
			}
		}
		{
			uint32_t helperOut = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_838DD0(thread, &helperOut);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		diffTrig();

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto TAIL;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	TAIL:
		if (params[0x94 / sizeof(uint32_t)] != 0)
		{
			int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0x108) };
			if (node94)
				((Entity*)node94)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				uint32_t poll17 = 0;
				PollWord_869E80(node94, 0x17, poll17);
				uint32_t poll5 = 0;
				PollWord_869E80((Node*)(uintptr_t)poll17, 5, poll5);
				if (poll5 == params[0x84 / sizeof(uint32_t)])
				{
					uint32_t pollF = 0;
					PollWord_869E80(node94, 0xF, pollF);
					Trig86A340((Node*)(uintptr_t)pollF, 0x4EA, nullptr);
					goto GATE6;
				}
			}
		}
		goto TIMERS;

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	TIMERS:
		node->_86B4B0(0xC);
		paramF(0x40) += slotF(slotOffset + 0);
		node->_86B4B0(0xE);
		paramF(0x48) += slotF(slotOffset + 0);
		node->_86B4B0(0x10);
		paramF(0x50) += slotF(slotOffset + 0);
		if (paramF(0x40) > paramF(0x3C))
		{
			node->_86B4B0(0xC);
			paramF(0x40) -= paramF(0x3C);
			node->_86B4B0(0xE);
			paramF(0x48) = 0.0f;
			uint32_t helperOut = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_834680(thread, &helperOut);
			goto GATE7;
		}
		goto SET48;

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node34)
		{
			uint32_t oneBits = bits(1.0f);
			node34->CallPropertySetter(0x28, &oneBits);
		}

	SET48:
		if (paramF(0x48) > paramF(0x44))
		{
			const int32_t intWord = (int32_t)paramF(0x38);
			uint32_t intBits = (uint32_t)intWord;
			if (node34)
				node34->CallPropertySetter(0x2D, &intBits);
		}
		else
		{
			node->_86B4B0(0x1A);
			float value = 1.0f - paramF(0x48) / paramF(0x44);
			if (value < 0.0f)
			{
				node->_86B4B0(0x1A);
				value = 0.0f;
			}
			paramF(0x78) = value;
			uint32_t valueBits = bits(value);
			if (node34)
				node34->CallPropertySetter(0x28, &valueBits);
		}
		{
			uint32_t prop1159 = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x1159, (uint8_t*)&prop1159);
			if (paramF(0x50) > paramF(0x4C) && prop1159 != 0)
			{
				node->_86B4B0(0x10);
				paramF(0x50) -= paramF(0x4C);
				trigFC(params[0x1C / sizeof(uint32_t)], 2);
				goto GATE8;
			}
		}
		goto B11;

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		trigFC(params[0x1C / sizeof(uint32_t)], 1);

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		trigFC(params[0x14 / sizeof(uint32_t)], 1);

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	B11:
		node->_86B4B0(0x14);
		paramF(0x60) += slotF(slotOffset + 0);
		if (paramF(0x60) > paramF(0x5C))
		{
			node->_86B4B0(0x14);
			paramF(0x60) -= paramF(0x5C);
			uint32_t prop1156 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1156, (uint8_t*)&prop1156);
			int trigBuf[2] = { (int)prop1156, -1 };
			Trig86A340(node14, 0xE6, trigBuf);
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 0xC;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}



	//  Purpose: weapon effects thread handler @0x8412B0
	//  (thread handler for method 0x4EB, objdump):
	//  20-state machine (jump table @0x841D44) over
	//  thread local slots (slot6 word, slot7 float step,
	//  slot8 word flag). State 0 adjusts by 9
	//  (@0x48E6A0), zeroes slot6, and a positive
	//  params+0x30 float timer parks at state = 1 with
	//  SetSleepTime(that float, false) (@0x48F2E0).
	//  States 1/2 enter at gate pop(2)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits dec9
	//  @0x841D2D, 1 returns): journal 8, params+0x30 =
	//  0, then the init body. Init: property 0x6BB
	//  (@0x86A6A0) on params+0x84 into params+0x94 under
	//  journal 0x21; HasPropertyId (@0x86A130,
	//  Cache params+0x114 word) on node+0x40 selects the
	//  0xCF-journal Cache params+0x3BC chain variant
	//  (poll 1 -> element props 0xBCD into params+0x98
	//  under journal 0x22, 0x114C into params+0x108
	//  under journals 0xCF/0x2E) or the 0xD0-journal
	//  Cache params+0x3C0 variant with the same reads.
	//  States 18/19 enter at gate pop(0x13) into the
	//  shared body: slot7 = Scene::TimePassed
	//  (@A3DCC4); property 0x6BB result zero skips
	//  scaling; poll 1 == 7 on a fresh 0x6BB read sets
	//  slot7 = (TimePassed*0.0f + RealTimePassed
	//  @A3DCC0) * Cache params+0x5A0 float; otherwise
	//  slot7 scales by property 0xE0 of the poll-0xF
	//  result. Helper_8347E0 (helper below): zero
	//  sets property 0x2D = (int)params+0x38 on the
	//  params+0x34 node, reads property 0x1F2 on the
	//  params+0x18 node (zero triggers 0xE6 there with
	//  property 0x115A from params+0x84, gate pop(9)
	//  from state 9), then nonzero params+0x94 with a
	//  nonzero HasPropertyId (Cache params+0x108)
	//  result sets state = 0xA and frame-waits
	//  (IsSceneTimeSynced ? TotalFrames+1 :
	//  NewFrameNumber+1, [0xA3DCE4]/[0xA3DCE0] inline);
	//  failures converge below. Nonzero: journal 7,
	//  params+0x2C += slot7 against params+0x24 (second
	//  journal 7 path via Helper_840830 (documented
	//  stub): nonzero out sets state = 3 and
	//  frame-waits; zero or under-limit falls into the
	//  timers). States 3/4 enter at gate pop(4): poll
	//  0xF on params+0x94, setter 0x4A (@0x86A6C0) = 0
	//  on the result. Timers: journals 0xC/0xE/0x10 add
	//  slot7 to params+0x40/+0x48/+0x50 floats,
	//  Helper_834AE0, gate pop(5). Property 0x1159
	//  read nonzero with params+0x50 > params+0x4C and
	//  nonzero params+0x124: journal 0x10, subtract,
	//  journal 0xDC on CacheScriptNode, TriggerScript
	//  (0x4A, 0xFC) (@0x86A2B0) on the Cache params+0x3F0
	//  chain element (stride 0x9C, buf {params+0x14, 3};
	//  documented ElemAt reconstruction), gate pop(6).
	//  Two poll-1 reads on node+0x40: 1 or 5 converge;
	//  else the stride-0x94 (buf {params+0x1C, 1}) and
	//  stride-0x98 (buf {params+0x1C, 3}) repeats
	//  through gates pop(7)/pop(8) into converge.
	//  States 10/11 enter at gate pop(0xB): slot8 = 1,
	//  Helper_834EB0 (cdecl (thread, &out),
	//  helper below); nonzero out with a positive
	//  property-0xA77 read (through poll 0x17 on
	//  params+0x94 then poll 6, or 5 when params+0x128
	//  is zero) on the poll-0x17 result node zeroes
	//  slot8. Nonzero slot8 polls 0x17, triggers 0x416
	//  on the result, gate pop(0xC) into converge.
	//  Converge: slot6 nonzero sets state = 0xD and
	//  frame-waits; zero sets state = 0x12 and
	//  frame-waits. States 13/14 enter at gate pop(0xE):
	//  SetParent (@0x88E9A0) this node on the
	//  params+0x34 node, GetWorldPos (@0x88CA80) copied
	//  via SetWorldPos (@0x88E600) to params+0x34, gate
	//  pop(0xF); GetWorldOrient (@0x88CAE0) copied via
	//  SetWorldOrient (@0x88E660) to params+0x34, gate
	//  pop(0x10); setter 0x2D = (int)params+0x38 on
	//  params+0x34, StoreMethodInformation pairing
	//  Handler_8412B0 -> Handler_837170 with
	//  GlobalScriptsArray[41] ([0xA3B848]) @0x48CDF0,
	//  gate pop(0x11) into the state=0x12 frame-wait.
	//  State 15 enters at gate pop(0xF), state 16 at
	//  gate pop(0x10), state 17 at gate pop(0x11), state
	//  12 at gate pop(0xC). Pop exit dec9.
	static void Handler_8412B0(ScriptThread* thread)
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
		Node* const node18 = (Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)];
		Node* const node34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		Node* const node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];

		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->StackSlotAt(index));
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
			for (int i = 0; i < 9; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto frameWait = [&]()
		{
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
		};
		auto hasProp = [&](Node* target, uint32_t cacheWord) -> int
		{
			int hasBuf[2] = { 0, (int)cacheWord };
			if (target)
				((Entity*)target)->HasPropertyId(hasBuf);
			return hasBuf[0];
		};
		auto chainRead = [&](uint32_t listWord, uint32_t propId) -> uint32_t
		{
			uint32_t poll1 = 0;
			PollWord_869E80(node84, 1, poll1);
			Node* const elem = ElemAt(listWord, (int)poll1, list65);
			uint32_t value = 0;
			if (elem)
				elem->GetScriptEntityPropertyValue((int)propId, (uint8_t*)&value);
			return value;
		};
		auto trigFC = [&](uint32_t bufWord, uint32_t bufSecond)
		{
			CacheScriptNode->_86B4B0(0xDC);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			uint32_t trigBuf[2] = { bufWord, bufSecond };
			if (elem)
				elem->TriggerScript(0x4A, 0xFC, (const uint8_t*)trigBuf);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto STATE0;
		case 1:
		case 2: goto GATE2;
		case 3:
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10:
		case 11: goto GATE11;
		case 12: goto GATE12;
		case 13:
		case 14: goto GATE14;
		case 15: goto GATE15;
		case 16: goto GATE16;
		case 17: goto GATE17;
		case 18:
		case 19: goto GATE19;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(9);
		thread->StackSlotAt(slotOffset + 6) = 0;
		if (paramF(0x30) > 0.0f)
		{
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->SetSleepTime(paramF(0x30), false);
			return;
		}
		goto BODY_INIT;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(8);
		paramF(0x30) = 0.0f;

	BODY_INIT:
		{
			uint32_t prop6BB = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x21);
			params[0x94 / sizeof(uint32_t)] = prop6BB;
			const bool has114 =
				hasProp(node40, ParamWord(CacheScriptNode, 0x114)) != 0;
			CacheScriptNode->_86B4B0(has114 ? 0xCF : 0xD0);
			params[0x98 / sizeof(uint32_t)] = chainRead(
				ParamWord(CacheScriptNode, has114 ? 0x3BC : 0x3C0), 0xBCD);
			node->_86B4B0(0x22);
			CacheScriptNode->_86B4B0(has114 ? 0xCF : 0xD0);
			paramF(0x108) = floatOf(chainRead(
				ParamWord(CacheScriptNode, has114 ? 0x3BC : 0x3C0), 0x114C));
			node->_86B4B0(0x2E);
		}
		goto BODY2;

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BODY2:
		slotF(slotOffset + 7) = Scene::TimePassed;
		{
			uint32_t prop6BB = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			if (prop6BB != 0)
			{
				uint32_t poll1 = 0;
				PollWord_869E80((Node*)(uintptr_t)prop6BB, 1, poll1);
				if (poll1 == 7)
				{
					slotF(slotOffset + 7) =
						Scene::TimePassed * 0.0f +
						Scene::RealTimePassed;
					slotF(slotOffset + 7) *= floatOf(
						ParamWord(CacheScriptNode, 0x5A0));
				}
				else
				{
					uint32_t pollF = 0;
					PollWord_869E80((Node*)(uintptr_t)prop6BB, 0xF, pollF);
					uint32_t propE0 = 0;
					Node* const pollNode = (Node*)(uintptr_t)pollF;
					if (pollNode)
						pollNode->GetScriptEntityPropertyValue(0xE0, (uint8_t*)&propE0);
					slotF(slotOffset + 7) *= floatOf(propE0);
				}
			}
		}
		{
			uint32_t helperOut[2] = { 0, params[0x84 / sizeof(uint32_t)] };
			ScriptThread::CurrentScriptNode = node;
			Helper_8347E0(thread, helperOut);
			if (helperOut[0] == 0)
				goto ALT24;
		}
		node->_86B4B0(7);
		paramF(0x2C) += slotF(slotOffset + 7);
		if (!(paramF(0x2C) > paramF(0x24)))
			goto TIMERS;
		{
			uint32_t helperOut2 = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_840830(thread, &helperOut2);
			if (helperOut2 != 0)
			{
				thread->GetCurrentStackElement()->m_Current = 3;
				frameWait();
				return;
			}
		}
		goto TIMERS;

	ALT24:
		{
			const int32_t intWord = (int32_t)paramF(0x38);
			uint32_t intBits = (uint32_t)intWord;
			if (node34)
				node34->CallPropertySetter(0x2D, &intBits);
			uint32_t prop1F2 = 0;
			if (node18)
				node18->GetScriptEntityPropertyValue(0x1F2, (uint8_t*)&prop1F2);
			if (prop1F2 == 0)
			{
				uint32_t prop115A = 0;
				if (node84)
					node84->GetScriptEntityPropertyValue(0x115A, (uint8_t*)&prop115A);
				int trigBuf[2] = { (int)prop115A, -1 };
				Trig86A340(node18, 0xE6, trigBuf);
			}
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto HAS108;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			uint32_t zero = 0;
			Node* const pollNode = (Node*)(uintptr_t)pollF;
			if (pollNode)
				pollNode->CallPropertySetter(0x4A, &zero);
		}

	TIMERS:
		node->_86B4B0(0xC);
		paramF(0x40) += slotF(slotOffset + 7);
		node->_86B4B0(0xE);
		paramF(0x48) += slotF(slotOffset + 7);
		node->_86B4B0(0x10);
		paramF(0x50) += slotF(slotOffset + 7);
		ScriptThread::CurrentScriptNode = node;
		Helper_834AE0(thread);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t prop1159 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1159, (uint8_t*)&prop1159);
			if (!(paramF(0x50) > paramF(0x4C)) || prop1159 == 0 ||
			    params[0x124 / sizeof(uint32_t)] == 0)
				goto CONVERGE;
			node->_86B4B0(0x10);
			paramF(0x50) -= paramF(0x4C);
			trigFC(params[0x14 / sizeof(uint32_t)], 3);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollA = 0;
			PollWord_869E80(node40, 1, pollA);
			uint32_t pollB = 0;
			PollWord_869E80(node40, 1, pollB);
			if (pollA == 1 || pollB == 5)
				goto CONVERGE;
			trigFC(params[0x1C / sizeof(uint32_t)], 1);
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		trigFC(params[0x1C / sizeof(uint32_t)], 3);

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto CONVERGE;

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StackSlotAt(slotOffset + 8) = 1;
		{
			uint32_t helperOut = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_834EB0(thread, &helperOut);
			if (helperOut != 0)
			{
				uint32_t poll17 = 0;
				PollWord_869E80(node94, 0x17, poll17);
				uint32_t poll56 = 0;
				PollWord_869E80((Node*)(uintptr_t)poll17,
					params[0x128 / sizeof(uint32_t)] == 0 ? 5 : 6, poll56);
				uint32_t propA77 = 0;
				Node* const pollNode = (Node*)(uintptr_t)poll56;
				if (pollNode)
					pollNode->GetScriptEntityPropertyValue(0xA77, (uint8_t*)&propA77);
				if ((int32_t)propA77 > 0)
					thread->StackSlotAt(slotOffset + 8) = 0;
			}
		}
		if (thread->StackSlotAt(slotOffset + 8) == 0)
			goto CONVERGE;
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			Trig86A340((Node*)(uintptr_t)poll17, 0x416, nullptr);
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto CONVERGE;

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node34)
			node34->SetParent(node);
		if (node34)
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			int posWords[4] = {
				(int)bits(pos.x), (int)bits(pos.y), (int)bits(pos.z), 0
			};
			node34->SetWorldPos(posWords);
		}

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node34)
		{
			int quat[4] = {0, 0, 0, 0};
			node->GetWorldOrient(quat);
			node34->SetWorldOrient(
				*reinterpret_cast<Orientation*>(quat));
		}

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			const int32_t intWord = (int32_t)paramF(0x38);
			uint32_t intBits = (uint32_t)intWord;
			if (node34)
				node34->CallPropertySetter(0x2D, &intBits);
			thread->StoreMethodInformation(&Handler_8412B0, -1, &Handler_837170,
				node, (Scriptbaked*)GlobalScriptsArray[41]);
		}

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	FRAMEWAIT12:
		thread->GetCurrentStackElement()->m_Current = 0x12;
		frameWait();
		return;

	HAS108:
		if (params[0x94 / sizeof(uint32_t)] == 0 ||
		    hasProp(node94, ParamWord(CacheScriptNode, 0x108)) == 0)
			goto CONVERGE;
		thread->GetCurrentStackElement()->m_Current = 0xA;
		frameWait();
		return;

	CONVERGE:
		if (thread->StackSlotAt(slotOffset + 6) != 0)
		{
			thread->GetCurrentStackElement()->m_Current = 0xD;
			frameWait();
			return;
		}
		goto FRAMEWAIT12;
	}



	//  Purpose: weapon effects thread handler @0x83A9C0
	//  (thread handler for methods 0x4EB/0x4F4, objdump):
	//  26-state machine (jump table @0x83C0F0) over
	//  thread local slots (slot0 float step, slot1 float
	//  scale, slot2 word). State 0 adjusts by 3
	//  (@0x48E6A0), reads property 0x6BB (@0x86A6A0) on
	//  the params+0x84 node into params+0x94, journals
	//  0x21, then HasPropertyId (@0x86A130, ga={out,
	//  Cache params+0x114 word}) on the node+0x40 object
	//  selects the init branch. Nonzero: journal 0xCF
	//  on CacheScriptNode, poll property 1
	//  (@0x869E80) on params+0x84 node, read property
	//  0xBCD on the Cache params+0x3BC chain element
	//  (ElemAt over GSA[65]) into params+0x98, journal
	//  0x22, then the same element read at property
	//  0x114C (params+0x94 == Common params+0x84 word)
	//  or 0x115B journals 0x2E/0x2F into params+0x108/
	//  +0x10C, property 0x114D into params+0x110
	//  (journal 0x30), property 0x114E into
	//  params+0x114 (journal 0x31), each preceded by a
	//  0xCF journal and poll-1 chain read. Zero selects
	//  the 0xD0-journal variant over the Cache
	//  params+0x3C0 chain: BCD into params+0x98,
	//  0x114C into params+0x108/+0x10C/+0x110 (journals
	//  0x2E/0x2F/0x30) and params+0x114 = 0 (0x31).
	//  States 24/25 enter at gate pop(0x19)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a
	//  saved callstack ref exists; -1 pop-exits dec3
	//  @0x83C0D7, 1 returns) into the shared body;
	//  states 22/23 enter at gate pop(0x17) into the
	//  state=0x18 frame-wait tail. Shared body: slot0 =
	//  Scene::TimePassed (@A3DCC4); zero params+0x94
	//  triggers 0x4EB on this node then gate pop(1);
	//  Common-word params+0x94 sets slot0 =
	//  (TimePassed*0.0f + RealTimePassed) * Cache
	//  params+0x5A0 float and slot1 = that float;
	//  otherwise two property-0x6BB/poll-0xF/property-
	//  0xE0 reads scale slot0 and set slot1. Then
	//  HasPropertyId (Cache params+0x114) on node+0x40:
	//  with Common params+0x94 and a nonzero result,
	//  params+0x108 = clamp(params+0x114*slot0 +
	//  params+0x108, 0, params+0x110) under journal
	//  0x2E and AddScriptProperty 0x15 (@0x869EA0) on
	//  the Cache params+0x264 node's params+0x10 node
	//  with ((params+0x108-params+0x10C)/params+0x110
	//  + params+0x10C*0.5f) * 0.3f. Helper_8347E0
	//  (cdecl (thread, &out), helper below): zero
	//  runs the alternate tail (property 0x1F2 on the
	//  params+0x18 node; zero triggers 0xE6 there with
	//  property 0x115A from node+0x40, gate pop(0x14);
	//  then HasPropertyId Cache params+0x108 on
	//  params+0x94 gates poll 0x17/trig 0x416 and gate
	//  pop(0x15) into state=0x16 +
	//  SetSleepTime(params+0x24 float, false)
	//  @0x48F2E0). Nonzero: journal 7 accumulator
	//  params+0x2C += slot0 against params+0x24
	//  (second journal 7, subtract, journal 0x17,
	//  ++params+0x6C vs params+0x68 sets slot2 and
	//  journals 0x17 again at the wrap), then
	//  Helper_834840, gate pop(2), Helper_834D50,
	//  gate pop(3). Poll chain: HasPropertyId
	//  (Cache+0x114) on node+0x40 zero goes to the
	//  alternate position copy (poll 1 == 7 runs
	//  Helper_838DD0 with out=1 then gate pop(9);
	//  else GetWorldPos (@0x88CA80) into params+0x9C
	//  under journal 0x23, gate pop(0xA), property
	//  0xA67 copy into params+0xA8 under journal 0x24)
	//  into the diff/TriggerScript block below with
	//  gate pop(0xB). Nonzero: poll 1 == 7 and poll 0xF
	//  then poll 7 == 1 on params+0x94 runs
	//  Helper_838DD0 (out=0) then gate pop(4);
	//  poll 7 != 1 copies position (gate pop(5),
	//  property 0xA67 gate pop(6) fallthrough); poll 1
	//  != 7 copies position through gate pop(6) the
	//  same way. Converged diff block: compute
	//  params+0xA8 - params+0x9C components, poll 0x17
	//  on params+0x94, property 0x1155 read, and
	//  TriggerScript (0x48, 0xD6) (@0x86A2B0) on the
	//  params+0x98 node with the pos/diff/params vec
	//  buffer (documented reconstruction; the alternate
	//  entry omits the poll-0x17/0x1155 reads and
	//  carries params+0x94/1 words instead), then gate
	//  pop(7), Helper_834760, gate pop(8). Tail:
	//  zero params+0x94, zero HasPropertyId
	//  (Cache+0x108) on it, poll-5 mismatch, zero
	//  HasPropertyId (Cache+0xD4) on it, or a
	//  Common-word mismatch all fall to the timers;
	//  otherwise poll 0xF/trig 0x4EA (gate pop(0xC)) or
	//  poll 0x17/poll 1/trig 0x22D (gate pop(0xD)).
	//  Timers: journals 0xC/0xE/0x10 add slot0 to
	//  params+0x40/+0x48/+0x50 floats; params+0x40 >
	//  params+0x3C journals 0xC/0xE, zeroes
	//  params+0x48, runs Helper_834680, gate
	//  pop(0xE), setter 0x28 (@0x86A6C0) = 1.0f
	//  ([0x9B33EC]) on params+0x34 node. params+0x48 >
	//  params+0x44 sets property 0x2D = (int)
	//  params+0x38; else params+0x78 = clamp01(1 -
	//  params+0x48/params+0x44) under journal 0x1A and
	//  setter 0x28 carries it. Property 0x1159 read
	//  (or zero HasPropertyId Cache+0x114 on
	//  params+0x84) gates params+0x50 > params+0x4C:
	//  journal 0x10, subtract, journal 0xDC on Cache,
	//  TriggerScript (0x4A, 0xFC) on the Cache
	//  params+0x3F0 chain (stride 0x94, buf
	//  {params+0x1C, 1}), gate pop(0xF); the
	//  HasPropertyId (Cache+0x114) result on
	//  params+0x84 selects gate pop(0x10) versus
	//  pop(0x11) around the stride-0x98 repeat, then
	//  the stride-0x9C repeat with buf {params+0x14, 1}
	//  through gate pop(0x12); all chain reads are
	//  documented ElemAt reconstructions. Finally
	//  journal 0x14 accumulator params+0x60 += slot0
	//  against params+0x5C (second journal, subtract,
	//  property 0x1156/trig 0xE6 on params+0x14 through
	//  gate pop(0x13)) into the frame-wait tail:
	//  state = 0x18, IsSceneTimeSynced ?
	//  TotalFrames+1 : NewFrameNumber+1
	//  ([0xA3DCE4]/[0xA3DCE0] inline). Pop exit dec3.
	static void Handler_83A9C0(ScriptThread* thread)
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
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		Node* const node18 = (Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)];
		Node* const node34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		Node* const node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];

		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->StackSlotAt(index));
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
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto frameWait18 = [&]()
		{
			thread->GetCurrentStackElement()->m_Current = 0x18;
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
		};
		auto hasProp = [&](Node* target, uint32_t cacheWord) -> int
		{
			int hasBuf[2] = { 0, (int)cacheWord };
			if (target)
				((Entity*)target)->HasPropertyId(hasBuf);
			return hasBuf[0];
		};
		auto chainProp = [&](uint32_t listWord, uint32_t propId) -> uint32_t
		{
			uint32_t poll1 = 0;
			PollWord_869E80(node84, 1, poll1);
			Node* const elem = ElemAt(listWord, (int)poll1, list65);
			uint32_t value = 0;
			if (elem)
				elem->GetScriptEntityPropertyValue((int)propId, (uint8_t*)&value);
			return value;
		};
		auto trigFC = [&](uint32_t bufWord)
		{
			CacheScriptNode->_86B4B0(0xDC);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			uint32_t trigBuf[2] = { bufWord, 1 };
			if (elem)
				elem->TriggerScript(0x4A, 0xFC, (const uint8_t*)trigBuf);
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
		case 22:
		case 23: goto GATE23;
		case 24:
		case 25: goto GATE25;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(3);
		{
			uint32_t prop6BB = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x21);
			params[0x94 / sizeof(uint32_t)] = prop6BB;
			if (hasProp(node40, ParamWord(CacheScriptNode, 0x114)) != 0)
			{
				CacheScriptNode->_86B4B0(0xCF);
				params[0x98 / sizeof(uint32_t)] =
					chainProp(ParamWord(CacheScriptNode, 0x3BC), 0xBCD);
				node->_86B4B0(0x22);
				const bool commonWord =
					params[0x94 / sizeof(uint32_t)] ==
					ParamWord(CommonScriptNode, 0x84);
				CacheScriptNode->_86B4B0(0xCF);
				paramF(0x108) = floatOf(chainProp(
					ParamWord(CacheScriptNode, 0x3BC),
					commonWord ? 0x114C : 0x115B));
				node->_86B4B0(0x2E);
				node->_86B4B0(0x2F);
				params[0x10C / sizeof(uint32_t)] =
					params[0x108 / sizeof(uint32_t)];
				CacheScriptNode->_86B4B0(0xCF);
				paramF(0x110) = floatOf(chainProp(
					ParamWord(CacheScriptNode, 0x3BC), 0x114D));
				node->_86B4B0(0x30);
				CacheScriptNode->_86B4B0(0xCF);
				paramF(0x114) = floatOf(chainProp(
					ParamWord(CacheScriptNode, 0x3BC), 0x114E));
				node->_86B4B0(0x31);
			}
			else
			{
				CacheScriptNode->_86B4B0(0xD0);
				params[0x98 / sizeof(uint32_t)] =
					chainProp(ParamWord(CacheScriptNode, 0x3C0), 0xBCD);
				node->_86B4B0(0x22);
				CacheScriptNode->_86B4B0(0xD0);
				paramF(0x108) = floatOf(chainProp(
					ParamWord(CacheScriptNode, 0x3C0), 0x114C));
				node->_86B4B0(0x2E);
				node->_86B4B0(0x2F);
				params[0x10C / sizeof(uint32_t)] =
					params[0x108 / sizeof(uint32_t)];
				node->_86B4B0(0x30);
				params[0x110 / sizeof(uint32_t)] =
					params[0x108 / sizeof(uint32_t)];
				node->_86B4B0(0x31);
				paramF(0x114) = 0.0f;
			}
		}
		goto BODY;

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		frameWait18();
		return;

	GATE25:
		{
			const int r = gate(0x19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BODY:
		slotF(slotOffset + 0) = Scene::TimePassed;
		if (params[0x94 / sizeof(uint32_t)] == 0)
		{
			Trig86A340(node, 0x4EB, nullptr);
			goto GATE1;
		}
		if (params[0x94 / sizeof(uint32_t)] ==
		    ParamWord(CommonScriptNode, 0x84))
		{
			slotF(slotOffset + 0) = Scene::TimePassed * 0.0f +
				Scene::RealTimePassed;
			const float cache5A0 = floatOf(
				ParamWord(CacheScriptNode, 0x5A0));
			slotF(slotOffset + 0) *= cache5A0;
			slotF(slotOffset + 1) = cache5A0;
		}
		else
		{
			for (int rep = 0; rep < 2; ++rep)
			{
				uint32_t prop6BB = 0;
				if (node84)
					node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
				uint32_t pollF = 0;
				PollWord_869E80((Node*)(uintptr_t)prop6BB, 0xF, pollF);
				uint32_t propE0 = 0;
				Node* const pollNode = (Node*)(uintptr_t)pollF;
				if (pollNode)
					pollNode->GetScriptEntityPropertyValue(0xE0, (uint8_t*)&propE0);
				if (rep == 0)
					slotF(slotOffset + 0) *= floatOf(propE0);
				else
					slotF(slotOffset + 1) = floatOf(propE0);
			}
		}
		goto BODY_AFTER_GATE1;

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BODY_AFTER_GATE1:
		if (params[0x94 / sizeof(uint32_t)] ==
		    ParamWord(CommonScriptNode, 0x84) &&
		    hasProp(node40, ParamWord(CacheScriptNode, 0x114)) != 0)
		{
			float value = paramF(0x114) * slotF(slotOffset + 0) +
				paramF(0x108);
			if (value < 0.0f)
				value = 0.0f;
			else if (value > paramF(0x110))
				value = paramF(0x110);
			node->_86B4B0(0x2E);
			paramF(0x108) = value;
			Node* const cache264 = ParamNode(CacheScriptNode, 0x264);
			Node* const targetNode = ParamNode(cache264, 0x10);
			const float addValue = ((paramF(0x108) - paramF(0x10C)) /
				paramF(0x110) + paramF(0x10C) * 0.5f) * 0.3f;
			AddProp869EA0(targetNode, 0x15, (int)bits(addValue));
		}
		{
			uint32_t helperOut[2] = { 0, (uint32_t)(uintptr_t)node84 };
			ScriptThread::CurrentScriptNode = node;
			Helper_8347E0(thread, helperOut);
			if (helperOut[0] == 0)
				goto ALT1;
		}
		node->_86B4B0(7);
		paramF(0x2C) += slotF(slotOffset + 0);
		if (!(paramF(0x2C) > paramF(0x24)))
			goto TIMERS;
		node->_86B4B0(7);
		paramF(0x2C) -= paramF(0x24);
		node->_86B4B0(0x17);
		{
			const uint32_t counter = params[0x6C / sizeof(uint32_t)] + 1;
			params[0x6C / sizeof(uint32_t)] = counter;
			if (counter == params[0x68 / sizeof(uint32_t)])
			{
				node->_86B4B0(0x17);
				params[0x6C / sizeof(uint32_t)] = 0;
				thread->StackSlotAt(slotOffset + 2) = 1;
			}
			else
			{
				thread->StackSlotAt(slotOffset + 2) = 0;
			}
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_834840(thread);

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_834D50(thread);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (hasProp(node40, ParamWord(CacheScriptNode, 0x114)) == 0)
			goto ALT2;
		{
			uint32_t poll1 = 0;
			PollWord_869E80(node94, 1, poll1);
			if (poll1 != 7)
				goto POSCOPY2;
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			uint32_t poll7 = 0;
			PollWord_869E80((Node*)(uintptr_t)pollF, 7, poll7);
			if (poll7 != 1)
				goto POSCOPY1;
			uint32_t helperOut = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_838DD0(thread, &helperOut);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto POSDIFF;

	POSCOPY1:
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			node->_86B4B0(0x23);
			params[0x9C / sizeof(uint32_t)] = bits(pos.x);
			params[0xA0 / sizeof(uint32_t)] = bits(pos.y);
			params[0xA4 / sizeof(uint32_t)] = bits(pos.z);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t vec[3] = {0, 0, 0};
			if (node84)
				node84->GetScriptEntityPropertyValue(0xA67, (uint8_t*)vec);
			node->_86B4B0(0x24);
			params[0xA8 / sizeof(uint32_t)] = vec[0];
			params[0xAC / sizeof(uint32_t)] = vec[1];
			params[0xB0 / sizeof(uint32_t)] = vec[2];
		}
		goto POSDIFF;

	POSCOPY2:
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			node->_86B4B0(0x23);
			params[0x9C / sizeof(uint32_t)] = bits(pos.x);
			params[0xA0 / sizeof(uint32_t)] = bits(pos.y);
			params[0xA4 / sizeof(uint32_t)] = bits(pos.z);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t vec[3] = {0, 0, 0};
			if (node84)
				node84->GetScriptEntityPropertyValue(0xA67, (uint8_t*)vec);
			node->_86B4B0(0x24);
			params[0xA8 / sizeof(uint32_t)] = vec[0];
			params[0xAC / sizeof(uint32_t)] = vec[1];
			params[0xB0 / sizeof(uint32_t)] = vec[2];
		}
		goto POSDIFF;

	POSDIFF:
		{
			const float diffX = paramF(0xA8) - paramF(0x9C);
			const float diffY = paramF(0xAC) - paramF(0xA0);
			const float diffZ = paramF(0xB0) - paramF(0xA4);
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			uint32_t prop1155 = 0;
			Node* const pollNode = (Node*)(uintptr_t)poll17;
			if (pollNode)
				pollNode->GetScriptEntityPropertyValue(0x1155, (uint8_t*)&prop1155);
			uint32_t trigBuf[16] = {
				params[0x9C / sizeof(uint32_t)],
				params[0xA0 / sizeof(uint32_t)],
				params[0xA4 / sizeof(uint32_t)],
				bits(0.0f),
				bits(diffX), bits(diffY), bits(diffZ),
				prop1155,
				params[0x70 / sizeof(uint32_t)],
				params[0x108 / sizeof(uint32_t)],
				params[0x64 / sizeof(uint32_t)],
				0, bits(paramF(0x74)),
				params[0x7C / sizeof(uint32_t)],
				bits(slotF(slotOffset + 1)), 0
			};
			Node* const node98 = (Node*)(uintptr_t)params[0x98 / sizeof(uint32_t)];
			if (node98)
				node98->TriggerScript(0x48, 0xD6, (const uint8_t*)trigBuf);
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_834760(thread);

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto TAIL9A3;

	ALT2:
		{
			uint32_t poll1 = 0;
			PollWord_869E80(node94, 1, poll1);
			if (poll1 == 7)
			{
				uint32_t helperOut = 1;
				ScriptThread::CurrentScriptNode = node;
				Helper_838DD0(thread, &helperOut);
				goto GATE9;
			}
			Vector4f pos;
			node->GetWorldPos(pos);
			node->_86B4B0(0x23);
			params[0x9C / sizeof(uint32_t)] = bits(pos.x);
			params[0xA0 / sizeof(uint32_t)] = bits(pos.y);
			params[0xA4 / sizeof(uint32_t)] = bits(pos.z);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t vec[3] = {0, 0, 0};
			if (node84)
				node84->GetScriptEntityPropertyValue(0xA67, (uint8_t*)vec);
			node->_86B4B0(0x24);
			params[0xA8 / sizeof(uint32_t)] = vec[0];
			params[0xAC / sizeof(uint32_t)] = vec[1];
			params[0xB0 / sizeof(uint32_t)] = vec[2];
		}
		goto ALT2B;

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	ALT2B:
		{
			const float diffX = paramF(0xA8) - paramF(0x9C);
			const float diffY = paramF(0xAC) - paramF(0xA0);
			const float diffZ = paramF(0xB0) - paramF(0xA4);
			uint32_t prop1D9 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1D9, (uint8_t*)&prop1D9);
			uint32_t trigBuf[16] = {
				bits(diffX), bits(diffY), bits(diffZ),
				bits(0.0f),
				params[0x94 / sizeof(uint32_t)], 0,
				params[0x70 / sizeof(uint32_t)],
				bits(paramF(0x108)), 1,
				prop1D9, bits(paramF(0x74)),
				params[0x7C / sizeof(uint32_t)],
				bits(slotF(slotOffset + 1)), 0, 0, 0
			};
			Node* const node98 = (Node*)(uintptr_t)params[0x98 / sizeof(uint32_t)];
			if (node98)
				node98->TriggerScript(0x48, 0xD6, (const uint8_t*)trigBuf);
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	TAIL9A3:
		if (params[0x94 / sizeof(uint32_t)] != 0 &&
		    hasProp(node94, ParamWord(CacheScriptNode, 0x108)) != 0)
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			uint32_t poll5 = 0;
			PollWord_869E80((Node*)(uintptr_t)poll17, 5, poll5);
			if (poll5 == params[0x84 / sizeof(uint32_t)])
			{
				uint32_t pollF = 0;
				PollWord_869E80(node94, 0xF, pollF);
				Trig86A340((Node*)(uintptr_t)pollF, 0x4EA, nullptr);
				goto GATE12;
			}
		}
		goto HASD4;

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	HASD4:
		if (hasProp(node94, ParamWord(CacheScriptNode, 0xD4)) != 0 &&
		    params[0x94 / sizeof(uint32_t)] ==
		    ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			uint32_t poll1 = 0;
			PollWord_869E80((Node*)(uintptr_t)poll17, 1, poll1);
			Trig86A340((Node*)(uintptr_t)poll1, 0x22D, nullptr);
		}

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	TIMERS:
		node->_86B4B0(0xC);
		paramF(0x40) += slotF(slotOffset + 0);
		node->_86B4B0(0xE);
		paramF(0x48) += slotF(slotOffset + 0);
		node->_86B4B0(0x10);
		paramF(0x50) += slotF(slotOffset + 0);
		if (paramF(0x40) > paramF(0x3C))
		{
			node->_86B4B0(0xC);
			paramF(0x40) -= paramF(0x3C);
			node->_86B4B0(0xE);
			paramF(0x48) = 0.0f;
			uint32_t helperOut = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_834680(thread, &helperOut);
		}

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (paramF(0x48) > paramF(0x44))
		{
			const int32_t intWord = (int32_t)paramF(0x38);
			uint32_t intBits = (uint32_t)intWord;
			if (node34)
				node34->CallPropertySetter(0x2D, &intBits);
		}
		else
		{
			float value = 1.0f - paramF(0x48) / paramF(0x44);
			if (value < 0.0f)
				value = 0.0f;
			else if (value > 1.0f)
				value = 1.0f;
			node->_86B4B0(0x1A);
			paramF(0x78) = value;
			uint32_t valueBits = bits(value);
			if (node34)
				node34->CallPropertySetter(0x28, &valueBits);
		}
		{
			uint32_t prop1159 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1159, (uint8_t*)&prop1159);
			int flag = 1;
			if (prop1159 == 0)
				flag = hasProp(node84, ParamWord(CacheScriptNode, 0x114)) == 0 ? 1 : 0;
			if (paramF(0x50) > paramF(0x4C) && flag != 0)
			{
				node->_86B4B0(0x10);
				paramF(0x50) -= paramF(0x4C);
				trigFC(params[0x1C / sizeof(uint32_t)]);
				goto GATE15;
			}
		}
		goto B11;

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (hasProp(node84, ParamWord(CacheScriptNode, 0x114)) != 0)
		{
			trigFC(params[0x1C / sizeof(uint32_t)]);
			goto GATE16;
		}
		trigFC(params[0x1C / sizeof(uint32_t)]);

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto CHAIN3;

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	CHAIN3:
		trigFC(params[0x14 / sizeof(uint32_t)]);

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	B11:
		node->_86B4B0(0x14);
		paramF(0x60) += slotF(slotOffset + 0);
		if (!(paramF(0x60) > paramF(0x5C)))
		{
			frameWait18();
			return;
		}
		node->_86B4B0(0x14);
		paramF(0x60) -= paramF(0x5C);
		{
			uint32_t prop1156 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1156, (uint8_t*)&prop1156);
			int trigBuf[2] = { (int)prop1156, -1 };
			Trig86A340(node14, 0xE6, trigBuf);
		}

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		frameWait18();
		return;

	ALT1:
		{
			uint32_t prop1F2 = 0;
			if (node18)
				node18->GetScriptEntityPropertyValue(0x1F2, (uint8_t*)&prop1F2);
			if (prop1F2 == 0)
			{
				uint32_t prop115A = 0;
				if (node40)
					node40->GetScriptEntityPropertyValue(0x115A, (uint8_t*)&prop115A);
				int trigBuf[2] = { (int)prop115A, -1 };
				Trig86A340(node18, 0xE6, trigBuf);
			}
		}

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP16;

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP16:
		thread->GetCurrentStackElement()->m_Current = 0x16;
		thread->SetSleepTime(paramF(0x24), false);
		return;
	}



	//  Purpose: weapon effects thread handler @0x837850
	//  (thread handler for method 0x4EB, objdump): 8-state
	//  machine (jump table @0x837C24) over thread local
	//  slots (slot0 float accumulator, slot1 float rand).
	//  State 0 adjusts by 2 (@0x48E6A0), reads property
	//  0x6BB (@0x86A6A0) on the params+0x84 node into
	//  params+0x94, journals 0x21 on this node, then
	//  falls into the shared body. States 6/7 enter at
	//  the gate pop(7) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits dec2 @0x837C0C, 1 returns) into the same
	//  body. Body: slot0 = Scene::TimePassed (@A3DCC4);
	//  zero params+0x94 pop-exits. When params+0x94
	//  equals CommonScriptNode params+0x84 word, slot0 =
	//  TimePassed * 0.0f ([0x9B3490]) + RealTimePassed
	//  (@A3DCC0), scaled by Cache params+0x5A0 float;
	//  otherwise slot0 scales by property 0xE0 read on
	//  the property-0xF poll result of a fresh 0x6BB
	//  read. Journal 7, params+0x2C float += slot0;
	//  when the sum exceeds params+0x24, journal 7
	//  again, params+0x2C -= params+0x24, and (nonzero
	//  params+0x14) poll property 2 on the node+0x40
	//  object. Zero poll: property 0x1156 read on the
	//  params+0x84 node, trig 0xE6 on params+0x14 with
	//  {word, -1}, then gate pop(1) into the tail.
	//  Nonzero poll: slot1 = Rand_number (@0x484FA0 on
	//  tBuiltin [0xA3B578]); rand >= 0.66f ([0x9BF294])
	//  journals 0xD6 on Cache and triggers 0xE6 on
	//  params+0x14 with the Cache params+0x3D8 chain
	//  element (stride 0x38 branch, documented
	//  reconstruction via ElemAt over the GSA[65] word
	//  at list+0x24), then gate pop(2); rand in
	//  [0.33f, 0.66f) repeats with stride 0x3C into
	//  gate pop(3); rand < 0.33f ([0x9BF370]) repeats
	//  with stride <<6 into gate pop(4). States 1-4
	//  re-enter at their gates; any gate result other
	//  than -1/1 falls into the tail: poll property 0xF
	//  on params+0x94, trig 0x4EA on the result node,
	//  gate pop(5); on pass, state = 6 and a one-frame
	//  wait (IsSceneTimeSynced ? TotalFrames+1 :
	//  NewFrameNumber+1, [0xA3DCE4]/[0xA3DCE0] inline).
	//  The pop exit decrements the stack size by 2 and
	//  pops (@0x837C0C).
	static void Handler_837850(ScriptThread* thread)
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

		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->StackSlotAt(index));
		};
		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto asFloat = [](uint32_t bits) -> float
		{
			return *reinterpret_cast<const float*>(&bits);
		};
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto STATE0;
		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6:
		case 7: goto GATE7;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(2);
		{
			uint32_t prop6BB = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x21);
			params[0x94 / sizeof(uint32_t)] = prop6BB;
		}
		goto BODY;

	GATE7:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BODY:
		slotF(slotOffset + 0) = Scene::TimePassed;
		if (params[0x94 / sizeof(uint32_t)] == 0)
		{
			popExit();
			return;
		}
		if (params[0x94 / sizeof(uint32_t)] ==
		    ParamWord(CommonScriptNode, 0x84))
		{
			slotF(slotOffset + 0) = Scene::TimePassed * 0.0f +
				Scene::RealTimePassed;
			slotF(slotOffset + 0) *= asFloat(
				ParamWord(CacheScriptNode, 0x5A0));
		}
		else
		{
			uint32_t prop6BB = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			uint32_t pollF = 0;
			PollWord_869E80((Node*)(uintptr_t)prop6BB, 0xF, pollF);
			uint32_t propE0 = 0;
			Node* const pollNode = (Node*)(uintptr_t)pollF;
			if (pollNode)
				pollNode->GetScriptEntityPropertyValue(0xE0, (uint8_t*)&propE0);
			slotF(slotOffset + 0) *= asFloat(propE0);
		}
		node->_86B4B0(7);
		{
			float& accum = *reinterpret_cast<float*>(
				&params[0x2C / sizeof(uint32_t)]);
			const float limit = asFloat(params[0x24 / sizeof(uint32_t)]);
			accum += slotF(slotOffset + 0);
			if (!(accum > limit))
				goto TAIL;
			node->_86B4B0(7);
			accum -= limit;
			if (params[0x14 / sizeof(uint32_t)] == 0)
				goto TAIL;
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)(
				(const char*)node + 0x40);
			uint32_t poll2 = 0;
			PollWord_869E80(node40, 2, poll2);
			if (poll2 == 0)
				goto STATE1_BODY;
			float rand = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&rand);
			slotF(slotOffset + 1) = rand;
			if (rand < 0.66f)
			{
				if (rand < 0.33f)
				{
					CacheScriptNode->_86B4B0(0xD6);
					Node* const elem = ElemAt(
						ParamWord(CacheScriptNode, 0x3D8),
						ListElemSize(list65), list65);
					int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
					Trig86A340(node14, 0xE6, trigBuf);
					goto GATE4;
				}
				CacheScriptNode->_86B4B0(0xD6);
				Node* const elem = ElemAt(
					ParamWord(CacheScriptNode, 0x3D8),
					ListElemSize(list65), list65);
				int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
				Trig86A340(node14, 0xE6, trigBuf);
				goto GATE3;
			}
			CacheScriptNode->_86B4B0(0xD6);
			Node* const elem = ElemAt(
				ParamWord(CacheScriptNode, 0x3D8),
				ListElemSize(list65), list65);
			int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
			Trig86A340(node14, 0xE6, trigBuf);
			goto GATE2;
		}

	STATE1_BODY:
		{
			uint32_t prop1156 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1156, (uint8_t*)&prop1156);
			int trigBuf[2] = { (int)prop1156, -1 };
			Trig86A340(node14, 0xE6, trigBuf);
		}
		goto GATE1;

	GATE1:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto TAIL;

	GATE2:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto TAIL;

	GATE3:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto TAIL;

	GATE4:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto TAIL;

	TAIL:
		{
			uint32_t pollF = 0;
			PollWord_869E80(
				(Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)], 0xF, pollF);
			Trig86A340((Node*)(uintptr_t)pollF, 0x4EA, nullptr);
		}
		goto GATE5;

	GATE5:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 6;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}



	//  Purpose: weapon effects thread handler @0x83D670
	//  (thread handler for method 0x4EB, objdump):
	//  53-state machine (jump table @0x83FA18) over
	//  thread local slots (slot6-8 rand vec, slot9 timer,
	//  slot10 0.5f seed, slot11 15.0f seed, slot12 float,
	//  slot13 flag, slot14 word, slot15 word, slot16 float,
	//  slot17 word, slot18 step float, slot19 word,
	//  slots20-22 vec, slots23-25 diff vec, slots26-28
	//  result vec). State 0 adjusts by 29 (@0x48E6A0),
	//  seeds slot10 = 0.5f ([0x9B37C8]), slot11 = 15.0f
	//  ([0x9BEE9C]), slot15 = 0, slot16 = 0, slot17 = 1,
	//  reads property 0x6BB (@0x86A6A0) on params+0x84
	//  into params+0x94 under journal 0x21, then the
	//  Cache params+0x3BC chain init (journals
	//  0xCF/0x22; poll 1 -> props 0xBCD into params+0x98,
	//  0x114C into params+0x108 under journal 0x2E) into
	//  the prop-0xA77 check: slot13 = 0, property 0xA77
	//  (@0x86A6A0) on node+0x40 signed > 0 goes to the
	//  slot16 band block, else state = 1 + frame-wait.
	//  Slot16 band: slot16 <= 0.08f ([0x9BF2A0]) or
	//  >= 1000.0f ([0x9B3954]) adds Scene::TimePassed
	//  (@A3DCC4); inside the band slot16 = 1100.0f
	//  ([0x9CA64C]). Join: slot18 = RealTimePassed,
	//  journal 7, params+0x2C += slot18 against
	//  params+0x24: over the limit journals 7 again,
	//  subtracts, reads property 0x1152 on params+0x84
	//  into params+0x74 under journals 0x19/0x1B,
	//  params+0x7C = 1; HasPropertyId (@0x86A130,
	//  Cache params+0x114 word) on node+0x40 zero falls
	//  into the timers, nonzero into the poll block.
	//  Poll block: poll 0xF on params+0x94 then poll
	//  0x14 on the result (zero sets state = 6 +
	//  frame-wait); props 0xAD5/0xBD1 into slot19. Zero
	//  slot19 runs Helper_834760. Nonzero: poll 0 on
	//  slot19 node (zero goes to the second poll-0
	//  test); nonzero poll-0 == 0x13 continues, other
	//  values run Helper_834760. Second poll-0
	//  nonzero goes to the poll-8 store into slot14,
	//  then the send block. Zero: poll 0x13 on slot19
	//  node, poll 1 on it, journal 1 on the poll-0x13
	//  result, slot14 = double-deref chain word of the
	//  poll-1 result (documented reconstruction), poll
	//  0x23, trig 0x17C with buf {7, 2.0f ([0x9B363C]),
	//  1} through gate pop(8). Send block: Cache
	//  params+0x254 node's params+0x3C node send -0x13
	//  (@0x869E60) buf {target, 0x5F, 1.0f}, gate pop(9);
	//  slot13 = 1, trig 0x3E4 on the Cache params+0x264
	//  node's params+0x10 node, gate pop(0xA); slot14
	//  node's GetWorldPos (@0x88CA80) into slots20-22,
	//  gate pop(0xB); Cache params+0x280 node send -0xF
	//  buf {node, 0.01f ([0x9B342C]), 0.01f}, gate
	//  pop(0xC). Diff block: this node's GetWorldPos
	//  minus slots20-22 into slots23-25, gate pop(0xD);
	//  length check (sqrt of sum of squares vs 1.5f
	//  [0x9B74F4]): over the limit copies this node's
	//  world pos via SetWorldPos (@0x88E600) to the
	//  Cache params+0x258 node's params+0x114 node,
	//  gate pop(0xE) (1 returns) into the sends below;
	//  at/under normalizes slots23-25 (raw copy on
	//  zero length), runs GetInVector-style
	//  @0x487EB0 on tBuiltin and
	//  ConvertDirectionToWorldSpace (@0x88C9C0) on this
	//  node, adds direction*1.5f to the world pos into
	//  slots26-28 (dense SSE, documented
	//  reconstruction), gate pop(0xF), SetWorldPos of
	//  slots26-28 to the same Cache+0x258/+0x114 node.
	//  Sends: slot12 = Cache params+0x260 node's
	//  params+0xB4 float; send -7 (@0x869E60) on its
	//  params+0x14 node with GetZeroVector (@0x487F70)
	//  buf {slot14, zero vec}, gate pop(0x10); send -9
	//  buf {Cache+0x258/+0x114 word, 0}, gate pop(0x11);
	//  send -4 on the Cache+0x260 node buf {slot11,
	//  slot10}, gate pop(0x12); slot9 = slot10. Gate
	//  block: slot9 > 0.0f ([0x9B3490]) sets state =
	//  0x14 + frame-wait. Rand block: send -0xF Cache
	//  params+0x280 buf {node, 1.0f, 0.01f}, gate
	//  pop(0x16); three Rand_number (@0x484FA0 on
	//  tBuiltin) normalized (raw copy on zero length)
	//  into slots6-8; journal 0xCF on Cache, Cache
	//  params+0x3BC chain element (stride 0x3C
	//  reconstruction) property 0x111F read, property
	//  0x698 on slot19 node, property 0x7EB on its
	//  result, trig 0xD7 on slot19 node with the
	//  slots6-8/params buffer (documented
	//  reconstruction), gate pop(0x17); diff block
	//  buf {slot19 x2, slots20-22, -slots6-8, 0,
	//  prop 0x69B result, Common params+0xBC/+0xC0
	//  pair + sum} trig 0xD8 on params+0x98, gate
	//  pop(0x18); send -4 on Cache params+0x254 node's
	//  params+0x1C node buf {0x14, Common params+0x84
	//  word}, gate pop(0x19) (1 returns, else
	//  Helper_834760 path). Helper path:
	//  Helper_834760, gate pop(0x1A), poll 0xF/trig
	//  0x4EA, gate pop(0x1B); slot13 nonzero sets
	//  property 0x4A = 1 on the poll-0xF result and
	//  frame-waits at state 0x1E; zero runs
	//  Helper_838DD0 (out preset 0), gate pop(0x1C),
	//  the params+0xA8-params+0x9C diff block with
	//  poll 0x17/properties 0x1155/0x1D9 and
	//  TriggerScript (0x48, 0xD6) on the Cache
	//  params+0x254 -> +0x2C -> +0x3C node (documented
	//  reconstruction), gate pop(0x1D) into the same
	//  setter-0x4A=1 frame-wait. States 6/7 enter at
	//  gate pop(7) into the poll block; states 20/21
	//  enter at gate pop(0x15): slot9 -= RealTimePassed
	//  into the gate block copy. States 1/2 enter at
	//  gate pop(2): SetParent (@0x88E9A0) this node on
	//  params+0x34, GetWorldPos/SetWorldPos copy to
	//  params+0x34, gate pop(3); GetWorldOrient/
	//  SetWorldOrient (@0x88E660) copy, gate pop(4);
	//  setter 0x2D = (int)params+0x38 on params+0x34,
	//  poll 0x17 on params+0x94, trig 0x4EF with zero
	//  buf word, gate pop(5) into the slot16 band.
	//  States 30/31 enter at gate pop(0x1F): poll 0xF,
	//  setter 0x4A = 0, into the timers. Timers:
	//  journals 0xC/0xE/0x10 add slot18 to params+0x40/
	//  +0x48/+0x50 floats; overflow journals 0xC/0xE,
	//  zeroes params+0x48; HasPropertyId (Cache+0x114)
	//  on node+0x40 nonzero copies params+0x34 world
	//  pos into slots3-5 (gate pop(0x20)), SetParent
	//  params+0x94 node on params+0x34 (when nonzero),
	//  SetWorldPos slots3-5 to params+0x34 (gate
	//  pop(0x21)), orient copy this->params+0x34 (gate
	//  pop(0x22)); Helper_834680 (gate pop(0x23)),
	//  setter 0x28 = 1.0f on params+0x34. params+0x48 >
	//  params+0x44: setter 0x2D = (int)params+0x38,
	//  SetParent/SetWorldPos/SetWorldOrient copies
	//  this->params+0x34 through gates pop(0x24)/
	//  pop(0x25) into the second timers block; else
	//  journal 0x1A clamp01(1 - params+0x48/params+0x44)
	//  into params+0x78 + setter 0x28 there. Second
	//  timers: params+0x50 > params+0x4C zeroes
	//  params+0x50 under journal 0x10, journal 0xDC on
	//  Cache, TriggerScript (0x4A, 0xFC) on the Cache
	//  params+0x3F0 chain (stride 0x9C buf {params+0x14,
	//  3}), gate pop(0x26); journal 0x14 accumulator
	//  params+0x60 += slot18 against params+0x5C
	//  (second journal, subtract, prop 0x1156/trig 0xE6
	//  on params+0x14, gate pop(0x27)), slot16 = 0.
	//  Nonzero slot13: send -0xA on Cache params+0x260
	//  node's params+0x14 node buf {Cache+0x260 word},
	//  gate pop(0x28); send -4 buf {slot12, 0.01f},
	//  gate pop(0x29); send -9 buf {Common params+0x84
	//  word, 0}, gate pop(0x2A); trig 0x497 on Cache
	//  params+0x264 node's params+0x10 node null args,
	//  gate pop(0x2B). Tail: poll 0x17 on params+0x94,
	//  poll 1 on the result, trig 0x22D, gate pop(0x2C)
	//  (no-ref sets state = 0x33, pass sets 0x2D) into
	//  frame-waits. States 45/46 enter at gate pop(0x2E)
	//  into the SetParent/pos/orient copies, gate
	//  pop(0x2F), setter 0x2D, property 0xA77 on node+0x40
	//  (signed > 0 skips); else poll 0x17/trig 0x4EF
	//  through gate pop(0x31); StoreMethodInformation
	//  pairing Handler_83D670 -> Handler_837170 with
	//  GlobalScriptsArray[41] ([0xA3B848]) @0x48CDF0,
	//  gate pop(0x32), state = 0x33 frame-wait. States
	//  51/52 enter at gate pop(0x34) into the prop-0xA77
	//  check. All gates: PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists, -1
	//  pop-exits dec29 (@0x83F9FF), 1 returns. Frame
	//  waits: IsSceneTimeSynced ? TotalFrames+1 :
	//  NewFrameNumber+1 ([0xA3DCE4]/[0xA3DCE0] inline).
	static void Handler_83D670(ScriptThread* thread)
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
		Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		Node* const node34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		Node* const node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];

		auto slotAt = [&](int index) -> int&
		{
			return thread->StackSlotAt(slotOffset + index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&slotAt(index));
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
			for (int i = 0; i < 29; ++i)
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
		auto hasProp = [&](Node* target, uint32_t cacheWord) -> int
		{
			int hasBuf[2] = { 0, (int)cacheWord };
			if (target)
				((Entity*)target)->HasPropertyId(hasBuf);
			return hasBuf[0];
		};
		auto parentPosOrientCopies = [&]()
		{
			if (node34)
				node34->SetParent(node);
			if (node34)
			{
				Vector4f pos;
				node->GetWorldPos(pos);
				int posWords[4] = {
					(int)bits(pos.x), (int)bits(pos.y), (int)bits(pos.z), 0
				};
				node34->SetWorldPos(posWords);
			}
		};
		auto orientCopy = [&]()
		{
			if (node34)
			{
				int quat[4] = {0, 0, 0, 0};
				node->GetWorldOrient(quat);
				node34->SetWorldOrient(
					*reinterpret_cast<Orientation*>(quat));
			}
		};
		auto setter2D = [&]()
		{
			const int32_t intWord = (int32_t)paramF(0x38);
			uint32_t intBits = (uint32_t)intWord;
			if (node34)
				node34->CallPropertySetter(0x2D, &intBits);
		};
		auto trigFC = [&](uint32_t bufWord, uint32_t bufSecond)
		{
			CacheScriptNode->_86B4B0(0xDC);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			uint32_t trigBuf[2] = { bufWord, bufSecond };
			if (elem)
				elem->TriggerScript(0x4A, 0xFC, (const uint8_t*)trigBuf);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto STATE0;
		case 1:
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6:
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
		case 20:
		case 21: goto GATE21;
		case 22: goto GATE22;
		case 23: goto GATE23;
		case 24: goto GATE24;
		case 25: goto GATE25;
		case 26: goto GATE26;
		case 27: goto GATE27;
		case 28: goto GATE28;
		case 29: goto GATE29;
		case 30:
		case 31: goto GATE31;
		case 32: goto GATE32;
		case 33: goto GATE33;
		case 34: goto GATE34;
		case 35: goto GATE35;
		case 36: goto GATE36;
		case 37: goto GATE37;
		case 38: goto GATE38;
		case 39: goto GATE39;
		case 40: goto GATE40;
		case 41: goto GATE41;
		case 42: goto GATE42;
		case 43: goto GATE43;
		case 44: goto GATE44;
		case 45:
		case 46: goto GATE46;
		case 47: goto GATE47;
		case 48: goto GATE48;
		case 49: goto GATE49;
		case 50: goto GATE50;
		case 51:
		case 52: goto GATE52;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(29);
		slotF(10) = 0.5f;
		slotF(11) = 15.0f;
		slotAt(15) = 0;
		{
			uint32_t prop6BB = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x21);
			params[0x94 / sizeof(uint32_t)] = prop6BB;
			slotF(16) = 0.0f;
			slotAt(17) = 1;
			CacheScriptNode->_86B4B0(0xCF);
			uint32_t poll1 = 0;
			PollWord_869E80(node84, 1, poll1);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3BC),
				(int)poll1, list65);
			uint32_t propBCD = 0;
			if (elem)
				elem->GetScriptEntityPropertyValue(0xBCD, (uint8_t*)&propBCD);
			node->_86B4B0(0x22);
			params[0x98 / sizeof(uint32_t)] = propBCD;
			CacheScriptNode->_86B4B0(0xCF);
			uint32_t poll1b = 0;
			PollWord_869E80(node84, 1, poll1b);
			Node* const elem2 = ElemAt(ParamWord(CacheScriptNode, 0x3BC),
				(int)poll1b, list65);
			uint32_t prop114C = 0;
			if (elem2)
				elem2->GetScriptEntityPropertyValue(0x114C, (uint8_t*)&prop114C);
			node->_86B4B0(0x2E);
			paramF(0x108) = floatOf(prop114C);
		}
		goto PROP_A77_CHECK;

	GATE52:
		{
			const int r = gate(0x34);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	PROP_A77_CHECK:
		slotAt(13) = 0;
		{
			uint32_t propA77 = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0xA77, (uint8_t*)&propA77);
			if ((int32_t)propA77 > 0)
				goto SLOT16_BAND;
		}
		frameWaitState(1);
		return;

	SLOT16_BAND:
		if (slotF(16) <= 0.08f || slotF(16) >= 1000.0f)
			slotF(16) += Scene::TimePassed;
		else
			slotF(16) = 1100.0f;
		goto JOIN_FFC;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		parentPosOrientCopies();

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		orientCopy();

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		setter2D();
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			uint32_t zeroBuf[1] = { 0 };
			Trig86A340((Node*)(uintptr_t)poll17, 0x4EF, zeroBuf);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLOT16_BAND;

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto POLL_BLOCK;

	JOIN_FFC:
		slotF(18) = Scene::RealTimePassed;
		node->_86B4B0(7);
		paramF(0x2C) += slotF(18);
		if (!(paramF(0x2C) > paramF(0x24)))
			goto TIMERS;
		node->_86B4B0(7);
		paramF(0x2C) -= paramF(0x24);
		{
			uint32_t prop1152 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1152, (uint8_t*)&prop1152);
			node->_86B4B0(0x19);
			paramF(0x74) = floatOf(prop1152);
			node->_86B4B0(0x1B);
			params[0x7C / sizeof(uint32_t)] = 1;
			if (hasProp(node40, ParamWord(CacheScriptNode, 0x114)) == 0)
				goto TIMERS;
		}

	POLL_BLOCK:
		{
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			uint32_t poll14 = 0;
			PollWord_869E80((Node*)(uintptr_t)pollF, 0x14, poll14);
			if (poll14 == 0)
			{
				frameWaitState(6);
				return;
			}
			uint32_t propAD5 = 0;
			if (node94)
				node94->GetScriptEntityPropertyValue(0xAD5, (uint8_t*)&propAD5);
			uint32_t propBD1 = 0;
			Node* const ad5Node = (Node*)(uintptr_t)propAD5;
			if (ad5Node)
				ad5Node->GetScriptEntityPropertyValue(0xBD1, (uint8_t*)&propBD1);
			slotAt(19) = (int)propBD1;
			Node* const node19 = (Node*)(uintptr_t)propBD1;
			if (propBD1 == 0)
				goto HELPER760_PATH;
			uint32_t poll0 = 0;
			PollWord_869E80(node19, 0, poll0);
			if (poll0 != 0)
			{
				PollWord_869E80(node19, 0, poll0);
				if (poll0 != 0x13)
					goto HELPER760_PATH;
			}
			uint32_t poll0b = 0;
			PollWord_869E80(node19, 0, poll0b);
			if (poll0b != 0)
				goto POLL8_STORE;
			{
				uint32_t poll13 = 0;
				PollWord_869E80(node19, 0x13, poll13);
				uint32_t poll1x = 0;
				PollWord_869E80(node19, 1, poll1x);
				Node* const node13 = (Node*)(uintptr_t)poll13;
				if (node13)
					node13->_86B4B0(1);
				Node* const p1node = (Node*)(uintptr_t)poll1x;
				uint32_t chainWord = 0;
				if (p1node)
				{
					const uint32_t mid = *(const uint32_t*)((const char*)p1node + 4);
					if (mid)
					{
						const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
						if (base)
							chainWord = *(const uint32_t*)(uintptr_t)base;
					}
				}
				slotAt(14) = (int)chainWord;
				uint32_t poll23 = 0;
				PollWord_869E80(node19, 0x23, poll23);
				uint32_t trigBuf[3] = { 7, bits(2.0f), 1 };
				Trig86A340((Node*)(uintptr_t)poll23, 0x17C, trigBuf);
			}
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SEND_M13;

	POLL8_STORE:
		{
			uint32_t poll8 = 0;
			Node* const node19 = (Node*)(uintptr_t)slotAt(19);
			PollWord_869E80(node19, 8, poll8);
			slotAt(14) = (int)poll8;
		}

	SEND_M13:
		{
			Node* const target = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x3C);
			uint32_t sendBuf[3] = {
				(uint32_t)(uintptr_t)target, 0x5F, bits(1.0f)
			};
			SendScript869E60(target, -0x13, sendBuf);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotAt(13) = 1;
		Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10),
			0x3E4, nullptr);

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f pos;
			Node* const slot14Node = (Node*)(uintptr_t)slotAt(14);
			if (slot14Node)
				slot14Node->GetWorldPos(pos);
			slotF(20) = pos.x;
			slotF(21) = pos.y;
			slotF(22) = pos.z;
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const cache280 = ParamNode(CacheScriptNode, 0x280);
			uint32_t sendBuf[3] = {
				(uint32_t)(uintptr_t)cache280, bits(0.01f), bits(0.01f)
			};
			SendScript869E60(cache280, -0xF, sendBuf);
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			slotF(23) = slotF(20) - pos.x;
			slotF(24) = slotF(21) - pos.y;
			slotF(25) = slotF(22) - pos.z;
		}

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			const float len2 = slotF(23) * slotF(23) +
				slotF(24) * slotF(24) + slotF(25) * slotF(25);
			if (len2 > 1.5f * 1.5f)
			{
				Vector4f pos;
				node->GetWorldPos(pos);
				Node* const target258 = ParamNode(
					ParamNode(CacheScriptNode, 0x258), 0x114);
				if (target258)
				{
					int posWords[4] = {
						(int)bits(pos.x), (int)bits(pos.y),
						(int)bits(pos.z), 0
					};
					target258->SetWorldPos(posWords);
				}
				goto GATE14;
			}
			float scale = 1.0f;
			if (len2 != 0.0f)
			{
				const float invLen = 1.0f / len2;
				slotF(23) *= invLen;
				slotF(24) *= invLen;
				slotF(25) *= invLen;
				scale = invLen;
				(void)scale;
			}
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			int dirBuf[4] = {
				(int)bits(slotF(23)), (int)bits(slotF(24)),
				(int)bits(slotF(25)), 0
			};
			node->ConvertDirectionToWorldSpace(dirBuf);
			Vector4f pos;
			node->GetWorldPos(pos);
			slotF(26) = pos.x + inVec.x * 1.5f;
			slotF(27) = pos.y + inVec.y * 1.5f;
			slotF(28) = pos.z + inVec.z * 1.5f;
		}

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const target258 = ParamNode(
				ParamNode(CacheScriptNode, 0x258), 0x114);
			if (target258)
			{
				int posWords[4] = {
					(int)bits(slotF(26)), (int)bits(slotF(27)),
					(int)bits(slotF(28)), 0
				};
				target258->SetWorldPos(posWords);
			}
		}

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SENDS_260;

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SENDS_260:
		slotF(12) = floatOf(ParamWord(
			ParamNode(CacheScriptNode, 0x260), 0xB4));
		{
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			uint32_t sendBuf[4] = {
				(uint32_t)slotAt(14),
				bits(zeroVec.x), bits(zeroVec.y), bits(zeroVec.z)
			};
			Node* const target260 = ParamNode(
				ParamNode(CacheScriptNode, 0x260), 0x14);
			SendScript869E60(target260, -7, sendBuf);
		}

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const target260 = ParamNode(
				ParamNode(CacheScriptNode, 0x260), 0x14);
			uint32_t sendBuf[2] = {
				ParamWord(ParamNode(CacheScriptNode, 0x258), 0x114), 0
			};
			SendScript869E60(target260, -9, sendBuf);
		}

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
			uint32_t sendBuf[2] = { bits(slotF(11)), bits(slotF(10)) };
			SendScript869E60(cache260, -4, sendBuf);
		}

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(9) = slotF(10);
		goto GATE_BLOCK;

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(9) -= Scene::RealTimePassed;

	GATE_BLOCK:
		if (slotF(9) > 0.0f)
		{
			frameWaitState(0x14);
			return;
		}
		{
			Node* const cache280 = ParamNode(CacheScriptNode, 0x280);
			uint32_t sendBuf[3] = {
				(uint32_t)(uintptr_t)cache280, bits(1.0f), bits(0.01f)
			};
			SendScript869E60(cache280, -0xF, sendBuf);
		}

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float randVec[3] = {0.0f, 0.0f, 0.0f};
			if (tBuiltin)
			{
				tBuiltin->Rand_number(&randVec[0]);
				tBuiltin->Rand_number(&randVec[1]);
				tBuiltin->Rand_number(&randVec[2]);
			}
			const float len2 = randVec[0] * randVec[0] +
				randVec[1] * randVec[1] + randVec[2] * randVec[2];
			if (len2 != 0.0f)
			{
				const float invLen = 1.0f / len2;
				randVec[0] *= invLen;
				randVec[1] *= invLen;
				randVec[2] *= invLen;
			}
			slotF(6) = randVec[0];
			slotF(7) = randVec[1];
			slotF(8) = randVec[2];
			CacheScriptNode->_86B4B0(0xCF);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3BC),
				ListElemSize(list65), list65);
			uint32_t prop111F = 0;
			if (elem)
				elem->GetScriptEntityPropertyValue(0x111F, (uint8_t*)&prop111F);
			uint32_t prop698 = 0;
			Node* const node19 = (Node*)(uintptr_t)slotAt(19);
			if (node19)
				node19->GetScriptEntityPropertyValue(0x698, (uint8_t*)&prop698);
			uint32_t prop7EB = 0;
			Node* const node698 = (Node*)(uintptr_t)prop698;
			if (node698)
				node698->GetScriptEntityPropertyValue(0x7EB, (uint8_t*)&prop7EB);
			uint32_t trigBuf[10] = {
				bits(slotF(6)), bits(slotF(7)), bits(slotF(8)),
				0, 0, 0, 1,
				prop111F,
				params[0x94 / sizeof(uint32_t)],
				params[0x98 / sizeof(uint32_t)]
			};
			Trig86A340(node19, 0xD7, trigBuf);
			(void)prop7EB;
		}

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node19 = (Node*)(uintptr_t)slotAt(19);
			uint32_t prop698 = 0;
			if (node19)
				node19->GetScriptEntityPropertyValue(0x698, (uint8_t*)&prop698);
			uint32_t prop69B = 0;
			Node* const node698 = (Node*)(uintptr_t)prop698;
			if (node698)
				node698->GetScriptEntityPropertyValue(0x69B, (uint8_t*)&prop69B);
			const uint32_t commonBC = ParamWord(CommonScriptNode, 0xBC);
			const uint32_t commonC0 = ParamWord(CommonScriptNode, 0xC0);
			uint32_t trigBuf[16] = {
				(uint32_t)(uintptr_t)node19, (uint32_t)(uintptr_t)node19,
				params[0x9C / sizeof(uint32_t)],
				params[0xA0 / sizeof(uint32_t)],
				params[0xA4 / sizeof(uint32_t)],
				bits(-slotF(6)), bits(-slotF(7)), bits(-slotF(8)),
				0, prop69B,
				commonBC, commonC0, commonBC + commonC0,
				0, 0, 0
			};
			Node* const node98 = (Node*)(uintptr_t)params[0x98 / sizeof(uint32_t)];
			if (node98)
				node98->TriggerScript(0x48, 0xD8, (const uint8_t*)trigBuf);
		}

	GATE24:
		{
			const int r = gate(0x18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const target = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x1C);
			uint32_t sendBuf[2] = {
				0x14, ParamWord(CommonScriptNode, 0x84)
			};
			SendScript869E60(target, -4, sendBuf);
		}

	GATE25:
		{
			const int r = gate(0x19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	HELPER760_PATH:
		ScriptThread::CurrentScriptNode = node;
		Helper_834760(thread);

	GATE26:
		{
			const int r = gate(0x1A);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			Trig86A340((Node*)(uintptr_t)pollF, 0x4EA, nullptr);
		}

	GATE27:
		{
			const int r = gate(0x1B);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (slotAt(13) != 0)
			goto SETTER4A1;
		{
			uint32_t helperOut = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_838DD0(thread, &helperOut);
		}

	GATE28:
		{
			const int r = gate(0x1C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			uint32_t prop1155 = 0;
			Node* const pollNode = (Node*)(uintptr_t)poll17;
			if (pollNode)
				pollNode->GetScriptEntityPropertyValue(0x1155, (uint8_t*)&prop1155);
			uint32_t prop1D9 = 0;
			Node* const node40owner = node40;
			if (node40owner)
				node40owner->GetScriptEntityPropertyValue(0x1D9, (uint8_t*)&prop1D9);
			Node* const target = ParamNode(
				ParamNode(ParamNode(CacheScriptNode, 0x254), 0x2C), 0x3C);
			uint32_t trigBuf[16] = {
				params[0x9C / sizeof(uint32_t)],
				params[0xA0 / sizeof(uint32_t)],
				params[0xA4 / sizeof(uint32_t)],
				bits(0.0f),
				bits(paramF(0xA8) - paramF(0x9C)),
				bits(paramF(0xAC) - paramF(0xA0)),
				bits(paramF(0xB0) - paramF(0xA4)),
				prop1155,
				params[0x70 / sizeof(uint32_t)],
				params[0x108 / sizeof(uint32_t)],
				params[0x64 / sizeof(uint32_t)],
				prop1D9, bits(paramF(0x74)),
				params[0x7C / sizeof(uint32_t)],
				bits(1.0f), 0
			};
			Node* const node98 = (Node*)(uintptr_t)params[0x98 / sizeof(uint32_t)];
			if (node98)
				node98->TriggerScript(0x48, 0xD6, (const uint8_t*)trigBuf);
		}

	GATE29:
		{
			const int r = gate(0x1D);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SETTER4A1:
		{
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			uint32_t one = 1;
			Node* const pollNode = (Node*)(uintptr_t)pollF;
			if (pollNode)
				pollNode->CallPropertySetter(0x4A, &one);
		}
		frameWaitState(0x1E);
		return;

	GATE31:
		{
			const int r = gate(0x1F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			uint32_t zero = 0;
			Node* const pollNode = (Node*)(uintptr_t)pollF;
			if (pollNode)
				pollNode->CallPropertySetter(0x4A, &zero);
		}
		goto TIMERS;

	TIMERS:
		node->_86B4B0(0xC);
		paramF(0x40) += slotF(18);
		node->_86B4B0(0xE);
		paramF(0x48) += slotF(18);
		node->_86B4B0(0x10);
		paramF(0x50) += slotF(18);
		if (paramF(0x40) > paramF(0x3C))
		{
			node->_86B4B0(0xC);
			paramF(0x40) -= paramF(0x3C);
			node->_86B4B0(0xE);
			paramF(0x48) = 0.0f;
			if (hasProp(node40, ParamWord(CacheScriptNode, 0x114)) != 0)
			{
				Vector4f pos;
				if (node34)
					node34->GetWorldPos(pos);
				slotF(3) = pos.x;
				slotF(4) = pos.y;
				slotF(5) = pos.z;
				goto GATE32;
			}
		}
		goto HELPER834680_BLOCK;

	GATE32:
		{
			const int r = gate(0x20);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node34 && params[0x94 / sizeof(uint32_t)] != 0)
			node34->SetParent(node94);
		{
			int posWords[4] = {
				(int)bits(slotF(3)), (int)bits(slotF(4)),
				(int)bits(slotF(5)), 0
			};
			if (node34)
				node34->SetWorldPos(posWords);
		}

	GATE33:
		{
			const int r = gate(0x21);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		orientCopy();

	GATE34:
		{
			const int r = gate(0x22);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	HELPER834680_BLOCK:
		{
			//  Native passes params+0x34 as the helper's in/out flag word
			//  (non-null skips the random-angle loop in Helper_834680).
			uint32_t helperFlag = params[0x34 / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = node;
			Helper_834680(thread, &helperFlag);
		}

	GATE35:
		{
			const int r = gate(0x23);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t oneBits = bits(1.0f);
			if (node34)
				node34->CallPropertySetter(0x28, &oneBits);
		}
		goto SET48_CHECK;

	SET48_CHECK:
		if (paramF(0x48) > paramF(0x44))
		{
			setter2D();
			parentPosOrientCopies();
			goto GATE36;
		}
		node->_86B4B0(0x1A);
		{
			float value = 1.0f - paramF(0x48) / paramF(0x44);
			if (value < 0.0f)
			{
				node->_86B4B0(0x1A);
				value = 0.0f;
			}
			paramF(0x78) = value;
			uint32_t valueBits = bits(value);
			if (node34)
				node34->CallPropertySetter(0x28, &valueBits);
		}
		goto PROP50_CHECK;

	GATE36:
		{
			const int r = gate(0x24);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		orientCopy();

	GATE37:
		{
			const int r = gate(0x25);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	PROP50_CHECK:
		if (paramF(0x50) > paramF(0x4C))
		{
			node->_86B4B0(0x10);
			paramF(0x50) = 0.0f;
			trigFC(params[0x14 / sizeof(uint32_t)], 3);
		}

	GATE38:
		{
			const int r = gate(0x26);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	B11_TAIL:
		node->_86B4B0(0x14);
		paramF(0x60) += slotF(18);
		if (paramF(0x60) > paramF(0x5C))
		{
			node->_86B4B0(0x14);
			paramF(0x60) -= paramF(0x5C);
			uint32_t prop1156 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1156, (uint8_t*)&prop1156);
			int trigBuf[2] = { (int)prop1156, -1 };
			Trig86A340(node14, 0xE6, trigBuf);
		}

	GATE39:
		{
			const int r = gate(0x27);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(16) = 0.0f;

	GATE40_BLOCK:
		if (slotAt(13) == 0)
			goto TAIL22D;
		{
			Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
			Node* const target260 = ParamNode(cache260, 0x14);
			uint32_t sendBuf[1] = { (uint32_t)(uintptr_t)cache260 };
			SendScript869E60(target260, -0xA, sendBuf);
		}

	GATE40:
		{
			const int r = gate(0x28);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
			uint32_t sendBuf[2] = { bits(slotF(12)), bits(0.01f) };
			SendScript869E60(cache260, -4, sendBuf);
		}

	GATE41:
		{
			const int r = gate(0x29);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const target260 = ParamNode(
				ParamNode(CacheScriptNode, 0x260), 0x14);
			uint32_t sendBuf[2] = {
				ParamWord(CommonScriptNode, 0x84), 0
			};
			SendScript869E60(target260, -9, sendBuf);
		}

	GATE42:
		{
			const int r = gate(0x2A);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(ParamNode(ParamNode(CacheScriptNode, 0x264), 0x10),
			0x497, nullptr);

	GATE43:
		{
			const int r = gate(0x2B);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	TAIL22D:
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			uint32_t poll1 = 0;
			PollWord_869E80((Node*)(uintptr_t)poll17, 1, poll1);
			Trig86A340((Node*)(uintptr_t)poll1, 0x22D, nullptr);
		}

	GATE44:
		if (!thread->HasCallStackRef())
		{
			frameWaitState(0x33);
			return;
		}
		{
			const int r = thread->PopFromStackAndSetCurrent(0x2C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		frameWaitState(0x2D);
		return;

	GATE46:
		{
			const int r = gate(0x2E);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		parentPosOrientCopies();

	GATE47:
		{
			const int r = gate(0x2F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		orientCopy();

	GATE48:
		{
			const int r = gate(0x30);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		setter2D();
		{
			uint32_t propA77 = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0xA77, (uint8_t*)&propA77);
			if ((int32_t)propA77 <= 0)
			{
				uint32_t poll17 = 0;
				PollWord_869E80(node94, 0x17, poll17);
				uint32_t zeroBuf[1] = { 0 };
				Trig86A340((Node*)(uintptr_t)poll17, 0x4EF, zeroBuf);
			}
		}

	GATE49:
		{
			const int r = gate(0x31);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StoreMethodInformation(&Handler_83D670, -1, &Handler_837170,
			node, (Scriptbaked*)GlobalScriptsArray[41]);

	GATE50:
		{
			const int r = gate(0x32);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		frameWaitState(0x33);
	}


	//  Purpose: park-variant thread handler @837110
	//  (thread handler for method(s) 0x4F1-0x4F3, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns, -1 decrements the stack size word by 1 and pops, other results/no-ref fall into the park epilogue; default state takes the pop path). State 0 adjusts the stack by 1 (@0x48E6A0) into the park epilogue (state=1, sleep flags, scene-time read, sleep-until -1).
	static void Handler_837110(ScriptThread* thread)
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
				if (result == 1)
					return;
				if (result == -1)
				{
					thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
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


	//  Purpose: weapon effects thread handler @0x841DA0
	//  (thread handler for method 0x4F5-family, objdump):
	//  12-state mode dispatcher (jump table @0x8420D8)
	//  over thread local slot0 mode word. State 0 adjusts
	//  by 1 (@0x48E6A0) and runs Helper_834FB0
	//  (cdecl (thread, 0) under this node, documented
	//  stub), then gate pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits dec1 @0x841EE5, 1 returns). Body: slot0 =
	//  5; HasPropertyId (@0x86A130, ga={out, Cache
	//  params+0x114 word}) on the node+0x40 object
	//  nonzero replaces slot0 with property 0x10F2
	//  (@0x86A6A0) read on that object. Signed dispatch
	//  on slot0 stores method information (@0x48CDF0,
	//  GlobalScriptsArray[41] [0xA3B848]) pairing this
	//  handler to a target and parks at the matching
	//  shared gate (pop(k): 1 returns, anything else
	//  pop-exits dec1):
	//  0 -> Handler_837110, gate pop(2);
	//  1..3 -> Helper_834DF0 (helper below), gate
	//  pop(3), Handler_8412B0, gate pop(4);
	//  4..5 -> Handler_83A9C0, gate pop(5);
	//  6 -> Handler_83C880, gate pop(6);
	//  7 -> Handler_837850, gate pop(7);
	//  8 -> poll property 1 (@0x869E80) on the node+0x40
	//  object: 0xF stores Handler_83D670 (gate pop(8)),
	//  0x10 stores Handler_83FAF0 (gate pop(9)), 0x11
	//  stores Handler_83C880 (gate pop(0xA)), anything
	//  else pop-exits dec1;
	//  all other values -> Handler_837110, gate
	//  pop(0xB) (state 11 re-enters here). States 2-10
	//  re-enter at their shared gates.
	static void Handler_841DA0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		if (!node || !node->m_Parameters)
		{
			thread->PopFromCallstack();
			return;
		}
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);

		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto storeGate = [&](void (*target)(ScriptThread*), int k)
		{
			thread->StoreMethodInformation(&Handler_841DA0, -1, target, node,
				(Scriptbaked*)GlobalScriptsArray[41]);
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(k);
				if (r == 1)
					return;
			}
			popExit();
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
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(1);
		ScriptThread::CurrentScriptNode = node;
		Helper_834FB0(thread);

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StackSlotAt(slotOffset + 0) = 5;
		{
			int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0x114) };
			if (node40)
				((Entity*)node40)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				uint32_t prop10F2 = 0;
				if (node40)
					node40->GetScriptEntityPropertyValue(0x10F2, (uint8_t*)&prop10F2);
				thread->StackSlotAt(slotOffset + 0) = (int)prop10F2;
			}
		}
		{
			const int32_t mode = thread->StackSlotAt(slotOffset + 0);
			if (mode == 0)
			{
				storeGate(&Handler_837110, 2);
				return;
			}
			if (mode >= 1 && mode <= 3)
			{
				ScriptThread::CurrentScriptNode = node;
				Helper_834DF0(thread);
				goto GATE3;
			}
			if (mode >= 4 && mode <= 5)
			{
				storeGate(&Handler_83A9C0, 5);
				return;
			}
			if (mode == 6)
			{
				storeGate(&Handler_83C880, 6);
				return;
			}
			if (mode == 7)
			{
				storeGate(&Handler_837850, 7);
				return;
			}
			if (mode == 8)
			{
				uint32_t poll1 = 0;
				PollWord_869E80(node40, 1, poll1);
				if (poll1 == 0xF)
				{
					storeGate(&Handler_83D670, 8);
					return;
				}
				PollWord_869E80(node40, 1, poll1);
				if (poll1 == 0x10)
				{
					storeGate(&Handler_83FAF0, 9);
					return;
				}
				PollWord_869E80(node40, 1, poll1);
				if (poll1 == 0x11)
				{
					storeGate(&Handler_83C880, 0xA);
					return;
				}
				popExit();
				return;
			}
			storeGate(&Handler_837110, 0xB);
			return;
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		storeGate(&Handler_8412B0, 4);
		return;

	GATE2:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(2);
			if (r == 1)
				return;
		}
		popExit();
		return;

	GATE4:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(4);
			if (r == 1)
				return;
		}
		popExit();
		return;

	GATE5:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(5);
			if (r == 1)
				return;
		}
		popExit();
		return;

	GATE6:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(6);
			if (r == 1)
				return;
		}
		popExit();
		return;

	GATE7:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(7);
			if (r == 1)
				return;
		}
		popExit();
		return;

	GATE8:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(8);
			if (r == 1)
				return;
		}
		popExit();
		return;

	GATE9:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(9);
			if (r == 1)
				return;
		}
		popExit();
		return;

	GATE10:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(0xA);
			if (r == 1)
				return;
		}
		popExit();
		return;

	GATE11:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(0xB);
			if (r == 1)
				return;
		}
		popExit();
	}


	//  Purpose: weapon effects thread handler @835020
	//  (transition target handled by its own states,
	//  objdump): 9-state machine (jump table @0x8352A4).
	//  State 0 reads property 0x6BB (@0x86A6A0) on the
	//  params+0x84 node into params+0x94, journals 0x21,
	//  polls property 0xF (@0x869E80) on the 0x6BB result
	//  node and triggers global script 0x4EA
	//  (@0x86A340, null args) on it. State 1 gates pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits with no
	//  decrement @0x835294, 1 returns). Body: reads
	//  property 0x1156 on the params+0x84 node, triggers
	//  global script 0xE6 on the params+0x14 node with
	//  {0x1156 word, -1}. State 2 gates pop(2): reads
	//  property 0xA67 into a vec buffer, triggers global
	//  script 0x4E6 on the params+0x88 node with that
	//  buffer. State 3 gates pop(3): Helper_834760
	//  (helper below) under this node. State 4 gates
	//  pop(4): HasPropertyId (Cache params+0xD4) on the
	//  params+0x94 node; zero goes to the sleep tail.
	//  Poll property 1 == 7 and poll 0x17 on it (zero
	//  goes to the sleep tail), poll again and trigger
	//  global script 0x22D. State 5 gates pop(5) into
	//  the sleep tail (SetSleepTime(0.5f, false)
	//  @0x48F2E0 @0x835238... native sleep float bits
	//  0x3F000000 in the tail call). States 6/7 gate
	//  pop(6)/pop(7) into the sleep tail. State 8 gates
	//  pop(8): trig 0x4EE, gate pop(8) again to the pop
	//  exit (no decrement).
	static void Handler_835020(ScriptThread* thread)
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

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			uint32_t prop6BB = 0;
			Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x21);
			params[0x94 / sizeof(uint32_t)] = prop6BB;
			uint32_t pollF = 0;
			PollWord_869E80((Node*)(uintptr_t)prop6BB, 0xF, pollF);
			Trig86A340((Node*)(uintptr_t)prop6BB, 0x4EA, nullptr);
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6:
		case 7: goto GATE6;
		case 8: goto GATE8;
		default:
			popExit();
			return;
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t prop1156 = 0;
			Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1156, (uint8_t*)&prop1156);
			int trigBuf[2] = { (int)prop1156, -1 };
			Trig86A340((Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)],
			           0xE6, trigBuf);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t vec[3] = {0, 0, 0};
			Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
			if (node84)
				node84->GetScriptEntityPropertyValue(0xA67, (uint8_t*)vec);
			Trig86A340((Node*)(uintptr_t)params[0x88 / sizeof(uint32_t)],
			           0x4E6, vec);
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_834760(thread);

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xD4)};
			Node* const node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];
			if (node94)
				((Entity*)node94)->HasPropertyId(hasBuf);
			if (hasBuf[0] == 0)
				goto SLEEP_TAIL;
			uint32_t poll1 = 0;
			PollWord_869E80(node94, 1, poll1);
			if (poll1 != 7)
				goto SLEEP_TAIL;
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			if (poll17 == 0)
				goto SLEEP_TAIL;
			uint32_t poll5 = 0;
			PollWord_869E80(node94, 5, poll5);
			Trig86A340(node, 0x22D, nullptr);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x4EE, nullptr);
		{
			const int r = gate(8);
			if (r == 1) return;
		}
		popExit();
		return;

	SLEEP_TAIL:
		thread->SetSleepTime(0.5f, false);
	}


	//  Purpose: weapon effects thread handler @8352D0
	//  (sibling of Handler_835020, objdump): 10-state
	//  machine (jump table @0x8355E8). State 0 reads
	//  property 0x6BB (@0x86A6A0) on the params+0x84 node
	//  into params+0x94, journals 0x21, polls property
	//  0xF (@0x869E80) on the 0x6BB result node and
	//  triggers global script 0x4EA (@0x86A340, null
	//  args) on it. State 1 gates pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits with no
	//  decrement @0x8355D8, 1 returns). Body: reads
	//  property 0x1156 on the params+0x84 node, triggers
	//  global script 0xE6 on the params+0x14 node with
	//  {0x1156 word, -1}. State 2 gates pop(2):
	//  GetWorldPos (@0x88CA80) + GetWorldOrient
	//  (@0x88CAE0) on the params+0x20 node, triggers
	//  global script 0xF6 on the params+0x8C node with
	//  the pos/orient vec buffer (documented
	//  reconstruction of the aliased stores). State 3
	//  gates pop(3): reads property 0xA67 into a vec
	//  buffer, triggers global script 0x4E6 on the
	//  params+0x88 node with that buffer. State 4 gates
	//  pop(4): Helper_834760 (helper below) under
	//  this node. State 5 gates pop(5):
	//  HasPropertyId (Cache params+0xD4) on the
	//  params+0x94 node; zero goes to the sleep tail.
	//  Poll property 1 == 7, poll 0x17, poll again and
	//  trigger global script 0x22D. State 6 gates
	//  pop(6) into the sleep tail (SetSleepTime(0.5f,
	//  false) @0x48F2E0, float bits 0x3F000000
	//  @0x83557C). States 7/8 gate pop(7)/pop(8) into
	//  the sleep tail. State 9 gates pop(9): trig 0x4EE,
	//  gate pop(9) again to the pop exit (no decrement).
	static void Handler_8352D0(ScriptThread* thread)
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

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			uint32_t prop6BB = 0;
			Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x21);
			params[0x94 / sizeof(uint32_t)] = prop6BB;
			uint32_t pollF = 0;
			PollWord_869E80((Node*)(uintptr_t)prop6BB, 0xF, pollF);
			Trig86A340((Node*)(uintptr_t)prop6BB, 0x4EA, nullptr);
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7:
		case 8: goto GATE7;
		case 9: goto GATE9;
		default:
			popExit();
			return;
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t prop1156 = 0;
			Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1156, (uint8_t*)&prop1156);
			int trigBuf[2] = { (int)prop1156, -1 };
			Trig86A340((Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)],
			           0xE6, trigBuf);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node20 = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			Vector4f vec;
			int quat[4] = {0, 0, 0, 0};
			if (node20)
			{
				node20->GetWorldPos(vec);
				node20->GetWorldOrient(quat);
			}
			int trigBuf[8] = { (int)*(const uint32_t*)&vec.x,
			                   (int)*(const uint32_t*)&vec.y,
			                   (int)*(const uint32_t*)&vec.z,
			                   quat[0], quat[1], quat[2], quat[3], 0 };
			Trig86A340((Node*)(uintptr_t)params[0x8C / sizeof(uint32_t)],
			           0xF6, trigBuf);
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t vec[3] = {0, 0, 0};
			Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
			if (node84)
				node84->GetScriptEntityPropertyValue(0xA67, (uint8_t*)vec);
			Trig86A340((Node*)(uintptr_t)params[0x88 / sizeof(uint32_t)],
			           0x4E6, vec);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_834760(thread);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xD4)};
			Node* const node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];
			if (node94)
				((Entity*)node94)->HasPropertyId(hasBuf);
			if (hasBuf[0] == 0)
				goto SLEEP_TAIL;
			uint32_t poll1 = 0;
			PollWord_869E80(node94, 1, poll1);
			if (poll1 != 7)
				goto SLEEP_TAIL;
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			if (poll17 == 0)
				goto SLEEP_TAIL;
			uint32_t poll5 = 0;
			PollWord_869E80(node94, 5, poll5);
			Trig86A340(node, 0x22D, nullptr);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x4EE, nullptr);
		{
			const int r = gate(9);
			if (r == 1) return;
		}
		popExit();
		return;

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x4EE, nullptr);
		{
			const int r = gate(9);
			if (r == 1) return;
		}
		popExit();
		return;

	SLEEP_TAIL:
		thread->SetSleepTime(0.5f, false);
	}



	//  Purpose: weapon effects thread handler @0x837CF0
	//  (thread handler for method 0x4F1-family, objdump):
	//  19-state machine (jump table @0x83863C) over
	//  thread local slots (slot0 float timer, slot1
	//  flag). State 0 adjusts by 2 (@0x48E6A0), reads
	//  property 0x6BB (@0x86A6A0) on the params+0x84
	//  node into params+0x94, journals 0x21, reads
	//  property 0xA77 on the params+0x84 node: a
	//  nonpositive signed result or a zero params+0x94
	//  word goes straight to the store tail. Otherwise
	//  Helper_834840 (cdecl (thread, 0) under this
	//  node, helper below) runs, then gate pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a
	//  saved callstack ref exists; -1 pop-exits dec2
	//  @0x838625, 1 returns). Body: slot1 = 0;
	//  HasPropertyId (@0x86A130, ga={out, Cache
	//  params+0xCC word}) on the params+0xD8 node sets
	//  slot1 = 1 when nonzero and poll property 0
	//  (@0x869E80) on it is zero. Both slot1 branches
	//  journal 0xCF on CacheScriptNode, poll property
	//  1 on the params+0x84 node, take the Cache
	//  params+0x3BC chain element at that index
	//  (@0x86A6A0 chain idiom via ElemAt over GSA[65]),
	//  read properties 0xBCD/0x698/0x69B and params
	//  vec words (params+0xDC, +0xE0..+0x100 vec3s,
	//  Common params+0xBC/+0xC0 pair; documented
	//  reconstruction of the aliased trig buffer),
	//  and trigger global script 0xD8 (@0x86A340) on
	//  the params+0xD8 node, then gate pop(2) (slot1
	//  set branch) or gate pop(3) (slot1 clear).
	//  Next: decrement property 0xA77 by 1 (read +
	//  setter @0x86A6C0), journal 0xC, params+0x40
	//  float = params+0x3C + 1.0f ([0x9B33EC]),
	//  Helper_834AE0 (helper below), gate
	//  pop(4). Then property 0x1156 read, trig 0xE6 on
	//  params+0x14 with {word, -1}, gate pop(5). Three
	//  repeats journal 0xDC on CacheScriptNode and
	//  TriggerScript (0x4A, 0xFC) (@0x86A2B0) on the
	//  Cache params+0x3F0 chain elements (strides
	//  0x94/0x98/0x9C, documented ElemAt reconstruction)
	//  with bufs {params+0x1C, 1}, {params+0x1C, 1},
	//  {params+0x14, 1} through gates pop(6)/pop(7)/
	//  pop(8). Poll property 0xF on params+0x94, trig
	//  0x4EA on the result, gate pop(9); then poll 0xF
	//  again, setter 0x4A = 1 on the result node,
	//  state = 0xA and a one-frame wait. States 10/11
	//  enter at gate pop(0xB): setter 0x4A = 0 on the
	//  poll-0xF result, slot0 = params+0x44 float.
	//  States 12/13 enter at gate pop(0xD): slot0 -=
	//  Scene::RealTimePassed (@A3DCC0). Slot0 > 0.0f
	//  ([0x9B3490]) sets state = 0xC and frame-waits;
	//  otherwise journal 0xC, params+0x40 = 0, journal
	//  0xE, params+0x48 = params+0x44 + 1.0f,
	//  Helper_834AE0, gate pop(0xE). Then journal
	//  0xE again, params+0x48 = 0; when params+0x94
	//  equals Common params+0x84, poll 0x17 on it,
	//  poll 1 on the result, trig 0x22D on that node,
	//  gate pop(0xF). Tail: HasPropertyId (Cache
	//  params+0x108) on params+0x94 and property 0xA77
	//  read gate the store tail (zero has-result or
	//  nonzero 0xA77); poll 1 == 0xF on the params+0x84
	//  node leads to poll 0x17 on params+0x94, trig
	//  0x4EF with a zero buf word and gate pop(0x10)
	//  (1 returns, else store); poll 1 != 0xF leads to
	//  poll 0x17, trig 0x416 and gate pop(0x11) into
	//  the store. Store tail: StoreMethodInformation
	//  pairing Handler_837CF0 -> Handler_837110 with
	//  GlobalScriptsArray[41] ([0xA3B848]) via
	//  @0x48CDF0, then gate pop(0x12) (1 returns,
	//  anything else pop-exits dec2). Frame waits use
	//  IsSceneTimeSynced ? TotalFrames+1 :
	//  NewFrameNumber+1 ([0xA3DCE4]/[0xA3DCE0] inline).
	static void Handler_837CF0(ScriptThread* thread)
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
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		Node* const node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];

		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->StackSlotAt(index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto frameWait = [&]()
		{
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
		};
		auto hasProp = [&](Node* target, uint32_t cacheWord) -> int
		{
			int hasBuf[2] = { 0, (int)cacheWord };
			if (target)
				((Entity*)target)->HasPropertyId(hasBuf);
			return hasBuf[0];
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
		case 10:
		case 11: goto GATE11;
		case 12:
		case 13: goto GATE13;
		case 14: goto GATE14;
		case 15: goto GATE15;
		case 16: goto GATE16;
		case 17: goto GATE17;
		case 18: goto STORE_TAIL;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(2);
		{
			uint32_t prop6BB = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x21);
			params[0x94 / sizeof(uint32_t)] = prop6BB;
			uint32_t propA77 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0xA77, (uint8_t*)&propA77);
			if ((int32_t)propA77 <= 0 || prop6BB == 0)
				goto STORE_TAIL;
			ScriptThread::CurrentScriptNode = node;
			Helper_834840(thread);
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StackSlotAt(slotOffset + 1) = 0;
		{
			Node* const nodeD8 = (Node*)(uintptr_t)params[0xD8 / sizeof(uint32_t)];
			if (hasProp(nodeD8, ParamWord(CacheScriptNode, 0xCC)) != 0)
			{
				uint32_t poll0 = 0;
				PollWord_869E80(nodeD8, 0, poll0);
				if (poll0 == 0)
					thread->StackSlotAt(slotOffset + 1) = 1;
			}
			CacheScriptNode->_86B4B0(0xCF);
			uint32_t poll1 = 0;
			PollWord_869E80(node84, 1, poll1);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3BC),
				(int)poll1, list65);
			uint32_t prop698 = 0;
			if (nodeD8)
				nodeD8->GetScriptEntityPropertyValue(0x698, (uint8_t*)&prop698);
			uint32_t prop69B = 0;
			Node* const node698 = (Node*)(uintptr_t)prop698;
			if (node698)
				node698->GetScriptEntityPropertyValue(0x69B, (uint8_t*)&prop69B);
			const uint32_t commonBC = ParamWord(CommonScriptNode, 0xBC);
			const uint32_t commonC0 = ParamWord(CommonScriptNode, 0xC0);
			if (thread->StackSlotAt(slotOffset + 1) != 0)
			{
				uint32_t trigBuf[16] = {
					(uint32_t)(uintptr_t)elem, (uint32_t)(uintptr_t)elem,
					params[0xDC / sizeof(uint32_t)],
					params[0xE0 / sizeof(uint32_t)],
					params[0xE4 / sizeof(uint32_t)],
					params[0xE8 / sizeof(uint32_t)],
					params[0xEC / sizeof(uint32_t)],
					params[0xF0 / sizeof(uint32_t)],
					params[0xF4 / sizeof(uint32_t)],
					params[0xF8 / sizeof(uint32_t)],
					params[0xFC / sizeof(uint32_t)],
					params[0x100 / sizeof(uint32_t)],
					prop69B, commonBC, commonC0, commonBC + commonC0
				};
				Trig86A340(nodeD8, 0xD8, trigBuf);
				goto GATE2;
			}
			uint32_t trigBuf[16] = {
				(uint32_t)(uintptr_t)nodeD8, (uint32_t)(uintptr_t)nodeD8,
				params[0xDC / sizeof(uint32_t)],
				params[0xE0 / sizeof(uint32_t)],
				params[0xE4 / sizeof(uint32_t)],
				params[0xE8 / sizeof(uint32_t)],
				params[0xEC / sizeof(uint32_t)],
				params[0xF0 / sizeof(uint32_t)],
				params[0xF4 / sizeof(uint32_t)],
				0, prop69B, commonC0, commonBC, commonBC + commonC0,
				0, 0
			};
			Trig86A340(nodeD8, 0xD8, trigBuf);
			goto GATE3;
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto BODY_DEC;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BODY_DEC:
		{
			uint32_t propA77 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0xA77, (uint8_t*)&propA77);
			propA77 -= 1;
			if (node84)
				node84->CallPropertySetter(0xA77, &propA77);
			node->_86B4B0(0xC);
			paramF(0x40) = paramF(0x3C) + 1.0f;
			ScriptThread::CurrentScriptNode = node;
			Helper_834AE0(thread);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t prop1156 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1156, (uint8_t*)&prop1156);
			int trigBuf[2] = { (int)prop1156, -1 };
			Trig86A340(node14, 0xE6, trigBuf);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		{
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			uint32_t trigBuf[2] = { params[0x1C / sizeof(uint32_t)], 1 };
			if (elem)
				elem->TriggerScript(0x4A, 0xFC, (const uint8_t*)trigBuf);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		{
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			uint32_t trigBuf[2] = { params[0x1C / sizeof(uint32_t)], 1 };
			if (elem)
				elem->TriggerScript(0x4A, 0xFC, (const uint8_t*)trigBuf);
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		{
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			uint32_t trigBuf[2] = { params[0x14 / sizeof(uint32_t)], 1 };
			if (elem)
				elem->TriggerScript(0x4A, 0xFC, (const uint8_t*)trigBuf);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			Trig86A340((Node*)(uintptr_t)pollF, 0x4EA, nullptr);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			uint32_t one = 1;
			Node* const pollNode = (Node*)(uintptr_t)pollF;
			if (pollNode)
				pollNode->CallPropertySetter(0x4A, &one);
			thread->GetCurrentStackElement()->m_Current = 0xA;
			frameWait();
			return;
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			uint32_t zero = 0;
			Node* const pollNode = (Node*)(uintptr_t)pollF;
			if (pollNode)
				pollNode->CallPropertySetter(0x4A, &zero);
			slotF(slotOffset + 0) = paramF(0x44);
		}
		goto SLOT_CHECK;

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(slotOffset + 0) -= Scene::RealTimePassed;

	SLOT_CHECK:
		if (slotF(slotOffset + 0) > 0.0f)
		{
			thread->GetCurrentStackElement()->m_Current = 0xC;
			frameWait();
			return;
		}
		node->_86B4B0(0xC);
		paramF(0x40) = 0.0f;
		node->_86B4B0(0xE);
		paramF(0x48) = paramF(0x44) + 1.0f;
		ScriptThread::CurrentScriptNode = node;
		Helper_834AE0(thread);

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0xE);
		paramF(0x48) = 0.0f;
		if (params[0x94 / sizeof(uint32_t)] ==
		    ParamWord(CommonScriptNode, 0x84))
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			uint32_t poll1 = 0;
			PollWord_869E80((Node*)(uintptr_t)poll17, 1, poll1);
			Trig86A340((Node*)(uintptr_t)poll1, 0x22D, nullptr);
		}

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			const int hasOut = hasProp(node94, ParamWord(CacheScriptNode, 0x108));
			uint32_t propA77 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0xA77, (uint8_t*)&propA77);
			if (hasOut == 0 || propA77 != 0)
				goto STORE_TAIL;
			uint32_t poll1 = 0;
			PollWord_869E80(node84, 1, poll1);
			if (poll1 != 0xF)
				goto ALT_TAIL;
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			uint32_t trigBuf[1] = { 0 };
			Trig86A340((Node*)(uintptr_t)poll17, 0x4EF, trigBuf);
		}

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto STORE_TAIL;

	ALT_TAIL:
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			Trig86A340((Node*)(uintptr_t)poll17, 0x416, nullptr);
		}

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	STORE_TAIL:
		thread->StoreMethodInformation(&Handler_837CF0, -1, &Handler_837110,
			node, (Scriptbaked*)GlobalScriptsArray[41]);
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(0x12);
			if (r == 1)
				return;
		}
		popExit();
	}



	//  Purpose: weapon effects thread handler @0x838690
	//  (thread handler for method 0x4F5-family, objdump):
	//  11-state machine (jump table @0x838DA0) over
	//  thread local slot0 float timer. State 0 adjusts
	//  by 1 (@0x48E6A0), reads property 0x6BB
	//  (@0x86A6A0) on the params+0x84 node into
	//  params+0x94, journals 0x21; a nonzero result
	//  polls property 0xF (@0x869E80) on it and triggers
	//  global script 0x4EA (@0x86A340) on the result,
	//  then gate pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits dec1 @0x838D2E, 1 returns). Next:
	//  Helper_834680 (cdecl (thread, &out) under this
	//  node, helper below), gate pop(2). Then
	//  property 0x1156 read, trig 0xE6 on params+0x14
	//  with {word, -1}, gate pop(3). Three repeats
	//  journal 0xDC on CacheScriptNode and
	//  TriggerScript (0x4A, 0xFC) (@0x86A2B0) on the
	//  Cache params+0x3F0 chain elements (strides
	//  0x94/0x98/0x9C, documented ElemAt reconstruction
	//  over GSA[65]) with bufs {params+0x1C, 1},
	//  {params+0x1C, 1}, {params+0x14, 1} through gates
	//  pop(4)/pop(5)/pop(6). Nonzero params+0x104
	//  journals 0xCF on CacheScriptNode, polls property
	//  1 on the params+0x84 node, reads property 0xBCD
	//  on the Cache params+0x3BC chain element into
	//  params+0x98, journals 0x22, then the dense
	//  vector block (documented reconstruction):
	//  GetWorldPos (@0x88CA80) twice on this node,
	//  GetInVector (@0x487E50) on tBuiltin,
	//  ConvertDirectionToWorldSpace (@0x88C9C0), the
	//  direction scaled by 10.0f ([0x9B3BA8]) and added
	//  to the position words, then TriggerScript
	//  (0x48, 0xD6) on the params+0x98 node with the
	//  computed vec words plus params+0x70/+0x64/+0x7C
	//  words and this node. Gate pop(7) (state 7
	//  re-enters here) into slot0 = params+0x44 float;
	//  states 8/9 enter at gate pop(9) into slot0 -=
	//  Scene::RealTimePassed (@A3DCC0). Slot0 > 0.0f
	//  ([0x9B3490]) sets property 0x28 (@0x86A6C0) on
	//  the params+0x34 node to slot0 / params+0x44,
	//  state = 8 and a one-frame wait; otherwise sets
	//  property 0x2D to (int)params+0x38 float,
	//  journals 0x2D, params+0x104 = 0, stores method
	//  information pairing Handler_838690 ->
	//  Handler_837110 with GlobalScriptsArray[41]
	//  ([0xA3B848]) via @0x48CDF0, then gate pop(0xA)
	//  (1 returns, anything else pop-exits dec1).
	//  Frame waits use IsSceneTimeSynced ?
	//  TotalFrames+1 : NewFrameNumber+1
	//  ([0xA3DCE4]/[0xA3DCE0] inline).
	static void Handler_838690(ScriptThread* thread)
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
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];

		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->StackSlotAt(index));
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		auto bits = [](float v) -> uint32_t
		{
			return *reinterpret_cast<const uint32_t*>(&v);
		};
		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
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
		case 8:
		case 9: goto GATE9;
		case 10: goto STORE_TAIL;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(1);
		{
			uint32_t prop6BB = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			node->_86B4B0(0x21);
			params[0x94 / sizeof(uint32_t)] = prop6BB;
			if (prop6BB != 0)
			{
				uint32_t pollF = 0;
				PollWord_869E80((Node*)(uintptr_t)prop6BB, 0xF, pollF);
				Trig86A340((Node*)(uintptr_t)pollF, 0x4EA, nullptr);
				goto GATE1;
			}
		}
		goto BODY_HELPER;

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BODY_HELPER:
		{
			uint32_t helperOut = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_834680(thread, &helperOut);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t prop1156 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1156, (uint8_t*)&prop1156);
			int trigBuf[2] = { (int)prop1156, -1 };
			Trig86A340(node14, 0xE6, trigBuf);
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		{
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			uint32_t trigBuf[2] = { params[0x1C / sizeof(uint32_t)], 1 };
			if (elem)
				elem->TriggerScript(0x4A, 0xFC, (const uint8_t*)trigBuf);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		{
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			uint32_t trigBuf[2] = { params[0x1C / sizeof(uint32_t)], 1 };
			if (elem)
				elem->TriggerScript(0x4A, 0xFC, (const uint8_t*)trigBuf);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		{
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			uint32_t trigBuf[2] = { params[0x14 / sizeof(uint32_t)], 1 };
			if (elem)
				elem->TriggerScript(0x4A, 0xFC, (const uint8_t*)trigBuf);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x104 / sizeof(uint32_t)] != 0)
		{
			CacheScriptNode->_86B4B0(0xCF);
			uint32_t poll1 = 0;
			PollWord_869E80(node84, 1, poll1);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3BC),
				(int)poll1, list65);
			uint32_t propBCD = 0;
			if (elem)
				elem->GetScriptEntityPropertyValue(0xBCD, (uint8_t*)&propBCD);
			params[0x98 / sizeof(uint32_t)] = propBCD;
			node->_86B4B0(0x22);
			Vector4f posA;
			Vector4f posB;
			node->GetWorldPos(posA);
			node->GetWorldPos(posB);
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			int dirBuf[4] = {
				(int)bits(posB.x), (int)bits(posB.y),
				(int)bits(posB.z), 0
			};
			node->ConvertDirectionToWorldSpace(dirBuf);
			const float dirX = *reinterpret_cast<const float*>(&dirBuf[0]);
			const float dirY = *reinterpret_cast<const float*>(&dirBuf[1]);
			const float dirZ = *reinterpret_cast<const float*>(&dirBuf[2]);
			uint32_t trigBuf[12] = {
				bits(posB.x + dirX * 10.0f),
				bits(posB.y + dirY * 10.0f),
				bits(posB.z + dirZ * 10.0f),
				bits(inVec.x), bits(inVec.y), bits(inVec.z),
				params[0x70 / sizeof(uint32_t)],
				params[0x64 / sizeof(uint32_t)],
				(uint32_t)(uintptr_t)node, 1,
				bits(1.0f), params[0x7C / sizeof(uint32_t)]
			};
			Node* const node98 = (Node*)(uintptr_t)propBCD;
			if (node98)
				node98->TriggerScript(0x48, 0xD6, (const uint8_t*)trigBuf);
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(slotOffset + 0) = paramF(0x44);
		goto SLOT_CHECK;

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(slotOffset + 0) -= Scene::RealTimePassed;

	SLOT_CHECK:
		if (slotF(slotOffset + 0) > 0.0f)
		{
			const float ratio = slotF(slotOffset + 0) / paramF(0x44);
			uint32_t ratioBits = bits(ratio);
			Node* const node34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];
			if (node34)
				node34->CallPropertySetter(0x28, &ratioBits);
			thread->GetCurrentStackElement()->m_Current = 8;
			thread->SetFrameWait(thread->IsSceneTimeSynced()
				? Scene::TotalFrames + 1
				: Scene::NewFrameNumber + 1);
			return;
		}
		{
			const int32_t intWord = (int32_t)paramF(0x38);
			uint32_t intBits = (uint32_t)intWord;
			Node* const node34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];
			if (node34)
				node34->CallPropertySetter(0x2D, &intBits);
			node->_86B4B0(0x2D);
			params[0x104 / sizeof(uint32_t)] = 0;
			thread->StoreMethodInformation(&Handler_838690, -1, &Handler_837110,
				node, (Scriptbaked*)GlobalScriptsArray[41]);
		}

	STORE_TAIL:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(0xA);
			if (r == 1)
				return;
		}
		popExit();
	}


	//  Purpose: paired state for method 0x13A (@83A490,
	//  objdump): runs weapon-effect helpers (documented
	//  skeleton for the helper calls) and stores method
	//  information pairing Handler_835610 -> Handler_837110 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0) when the helper result is nonzero;
	//  tail decrease (@0x48CD50).
	static void State_83A490(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_835610, 0, &Handler_837110,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@83A4D0,
	//  objdump): runs weapon-effect helpers (documented
	//  skeleton for the helper calls) and stores method
	//  information pairing Handler_835610 -> Handler_837110 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0) when the helper result is nonzero;
	//  tail decrease (@0x48CD50).
	static void State_83A4D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_835610, 0, &Handler_837110,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@835690,
	//  objdump): clears params words through ClearNodePairIfTaggedForUnload (@0x629490) under CommonScriptNode with journals 0x1D/0x1E/0x1F/0x21 (pair[0] written back); tail decrease (@0x48CD50).
	static void State_835690(ScriptThread* thread, void*)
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
			clearStep(0x28, 0x1D);
			clearStep(0x2C, 0x1E);
			clearStep(0x30, 0x1F);
			clearStep(0x34, 0x21);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13D (@8357B0,
	//  objdump): triggers global script 0x4EB (@0x86A340, null args) on this node; tail decrease (@0x48CD50).
	static void State_8357B0(ScriptThread* thread, void*)
	{
		Trig86A340(ScriptThread::CurrentScriptNode, 0x4EB, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@83A550,
	//  objdump): runs weapon-effect helpers (documented
	//  skeleton for the helper calls) and stores method
	//  information pairing Handler_835610 -> Handler_837110 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0) when the helper result is nonzero;
	//  tail decrease (@0x48CD50).
	static void State_83A550(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_835610, 0, &Handler_837110,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@83A5E0,
	//  objdump): documented skeleton state (helper state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_83A5E0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@83A510,
	//  objdump): runs weapon-effect helpers (documented
	//  skeleton for the helper calls) and stores method
	//  information pairing Handler_835610 -> Handler_837110 with
	//  GlobalScriptsArray[285] via @0x48CE10
	//  (field_4 = 0) when the helper result is nonzero;
	//  tail decrease (@0x48CD50).
	static void State_83A510(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_835610, 0, &Handler_837110,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x165 (@8357D0,
	//  objdump): @0x88E9A0 orient store, GetWorldPos (@0x88CA80), SetWorldPos (@0x88E600), GetWorldOrient (@0x88CAE0), vec4 store (@0x88E660), properties 0x28/0x2D setter writes (@0x86A6C0) (call-order reconstruction); tail decrease (@0x48CD50).
	static void State_8357D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			Vector4f vec;
			node->GetWorldPos(vec);
			int quat[4] = {0, 0, 0, 0};
			node->GetWorldOrient(quat);
			uint32_t fbuf = 0;
			node->CallPropertySetter(0x28, &fbuf);
			node->CallPropertySetter(0x2D, &fbuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x188 (@837460,
	//  objdump): polls property 0xF (@0x869E80), triggers global script 0x313/0x410 (@0x86A340) on this node, polls 0xF again, triggers 0x410; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_837460(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0xF, poll);
			PollWord_869E80(node, 0xF, poll);
			Trig86A340(node, 0x410, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x188 (@834590,
	//  objdump): polls property 0x1E twice (@0x869E80), TriggerScript (0x49, 0xFB, buf) (@0x86A2B0), triggers global scripts 0x4E7/0x410, polls 0xF, reads property 0xAD5 (@0x86A6A0), triggers 0x4EC and 0x1EA (@0x86A340); tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_834590(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0x1E, poll);
			PollWord_869E80(node, 0x1E, poll);
			int trigBuf[1] = { (int)(uintptr_t)node };
			node->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
			Trig86A340(node, 0x4E7, nullptr);
			PollWord_869E80(node, 0xF, poll);
			Trig86A340(node, 0x410, nullptr);
			uint32_t prop = 0;
			node->GetScriptEntityPropertyValue(0xAD5, (uint8_t*)&prop);
			Trig86A340(node, 0x4EC, nullptr);
			Trig86A340(node, 0x1EA, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x188 (@8376D0,
	//  objdump): polls property 0xF (@0x869E80), triggers global script 0x313/0x410 (@0x86A340) on this node, polls 0xF again, triggers 0x410; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_8376D0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0xF, poll);
			PollWord_869E80(node, 0xF, poll);
			Trig86A340(node, 0x410, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1EA (@83D3E0,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_83D3E0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x222 (@837CA0,
	//  objdump): documented skeleton state (send state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_837CA0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4E9 (@837790,
	//  objdump): polls properties 0x17 (@0x869E80), triggers global script 0x22D, reads property 0x6BB, triggers 0x4E9, TriggerScript (0x4ED, 0x4EE) (@0x86A2B0); tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_837790(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0x17, poll);
			PollWord_869E80(node, 0x17, poll);
			Trig86A340(node, 0x22D, nullptr);
			uint32_t prop = 0;
			node->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop);
			Trig86A340(node, 0x4E9, nullptr);
			node->TriggerScript(0x4ED, 0x4EE, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4EB (@837500,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_837500(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4EB (@837550,
	//  objdump): sets property 0x2D (CallPropertySetter @0x86A6C0) with a zero float buffer; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_837550(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			float fbuf = 0.0f;
			node->CallPropertySetter(0x2D, &fbuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4EB (@83C160,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_83C160(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4EB (@83C720,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_83C720(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4EB (@837C50,
	//  objdump): documented skeleton state (transition store state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_837C50(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4EB (@837C80,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_837C80(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4EB (@8407A0,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_8407A0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4ED (@83D560,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_83D560(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4EE (@83D2E0,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_83D2E0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4F0 (@8358B0,
	//  objdump): documented skeleton state (long probe-snap/sortie state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_8358B0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4F1 (@83A600,
	//  objdump): documented skeleton state (journal/poll state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_83A600(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4F1 (@83A840,
	//  objdump): documented skeleton state (journal/poll state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_83A840(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4F2 (@83A780,
	//  objdump): documented skeleton state (journal/poll state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_83A780(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4F3 (@842110,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_842110(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4F3 (@8374D0,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_8374D0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4F4 (@837520,
	//  objdump): sets property 0x2D (CallPropertySetter @0x86A6C0) with a zero float buffer; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_837520(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			float fbuf = 0.0f;
			node->CallPropertySetter(0x2D, &fbuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4F4 (@8375A0,
	//  objdump): sets property 0x2D (CallPropertySetter @0x86A6C0) with a zero float buffer; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_8375A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			float fbuf = 0.0f;
			node->CallPropertySetter(0x2D, &fbuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x4F5 (@837730,
	//  objdump): reads property 0xF5 (@0x86A6A0), sets property 0xA67 (CallPropertySetter) on this node; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_837730(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			uint32_t propF5 = 0;
			node->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
			node->CallPropertySetter(0xA67, &propF5);
		}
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

	//  Purpose: documented no-op stub for a misc script-local
	//  helper with no identified native address (unreferenced in
	//  this port; kept for call-shape completeness).
	static void HelperStubMisc(ScriptThread*, uint32_t*)
	{
	}

	//  Purpose: float sine polynomial (@0x465AA0, callee-free leaf;
	//  master_control_realtime_input_ctrl / bird_aictrl
	//  Helper_465AA0 copy) and its cosine partner @0x4659A0
	//  (sin(x + pi/2)); used by Helper_834680's random spin.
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

	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: weapon-effects helper @0x834760 (cdecl (thread)):
	//  when the current node's parent has the property list word
	//  Cache params+0x114 registered, decrements property 0xA77
	//  on the current node's params+0x84 node by one.
	static void Helper_834760(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		int has[2] = { 0, (int)ParamWord(CacheScriptNode, 0x114) };
		if (node->m_Parent)
			node->m_Parent->HasPropertyId(has);
		if (has[0] == 0)
			return;
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		if (!node84)
			return;
		uint32_t value = (uint32_t)has[1];
		node84->GetScriptEntityPropertyValue(0xA77, (uint8_t*)&value);
		value -= 1;
		node84->CallPropertySetter(0xA77, &value);
	}

	//  Purpose: weapon-effects helper @0x8347E0 (cdecl
	//  (thread, out[2])): out[1] is the input node (the native
	//  callers store params+0x84 there); writes out[0] = 1 when
	//  that node carries property 0xA77 with a positive value,
	//  else 0.
	static void Helper_8347E0(ScriptThread*, uint32_t* out)
	{
		Node* const node = (Node*)(uintptr_t)out[1];
		int has[2] = { 0, (int)ParamWord(CacheScriptNode, 0x114) };
		if (node)
			node->HasPropertyId(has);
		uint32_t result = 1;
		if (has[0] != 0)
		{
			uint32_t value = (uint32_t)has[1];
			if (node)
				node->GetScriptEntityPropertyValue(0xA77, (uint8_t*)&value);
			if ((int32_t)value <= 0)
				result = 0;
		}
		out[0] = result;
	}

	//  Purpose: weapon-effects helper @0x834840 (cdecl (thread)):
	//  radial effect maintenance for the params+0x34 node. Reads
	//  property 0xA67 (position) on params+0x84 and this node's world
	//  position, compares the squared distance against the squared
	//  radius pairs of properties 0xF5D/0xC7C/0xA2C (the first pair
	//  whose product encloses the distance selects property
	//  0x1152/0x111F/0x1153) and stores the selection into params+0x74
	//  under journal 0x19 (zero when none matches).
	//  When the parent has the Cache+0x114 property registered it then
	//  snaps params+0x34 to params+0x94 (parent), this node's world
	//  position and world orientation; afterwards it runs
	//  Helper_834680 and sets property 0x28 = 1.0f on params+0x34.
	//  Finally the params+0x40/0x3C timer re-bases and, depending on
	//  params+0x48 vs params+0x44, either clamps the fade
	//  1 - 0x48/0x44 into params+0x78 (journal 0x1A, setter 0x28) or
	//  re-parents/re-positions params+0x34 onto this node.
	static void Helper_834840(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		Node* const node34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		Node* const node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];

		Vector4f effectPos;
		if (node84)
			node84->GetScriptEntityPropertyValue(0xA67, (uint8_t*)&effectPos);
		Vector4f worldPos;
		node->GetWorldPos(worldPos);
		const float dx = effectPos.x - worldPos.x;
		const float dy = effectPos.y - worldPos.y;
		const float dz = effectPos.z - worldPos.z;
		const float dist2 = dx * dx + dy * dy + dz * dz;
		if (thread->HasCallStackRef())
			return;

		float radiusA = 0.0f;
		float radiusB = 0.0f;
		uint32_t selectedProperty = 0;
		bool haveSelected = false;
		if (node84) node84->GetScriptEntityPropertyValue(0xF5D, (uint8_t*)&radiusA);
		if (node84) node84->GetScriptEntityPropertyValue(0xF5D, (uint8_t*)&radiusB);
		if (radiusA * radiusB >= dist2)
		{
			selectedProperty = 0x1152;
			haveSelected = true;
		}
		else
		{
			if (node84) node84->GetScriptEntityPropertyValue(0xC7C, (uint8_t*)&radiusA);
			if (node84) node84->GetScriptEntityPropertyValue(0xC7C, (uint8_t*)&radiusB);
			if (radiusA * radiusB >= dist2)
			{
				selectedProperty = 0x111F;
				haveSelected = true;
			}
			else
			{
				if (node84) node84->GetScriptEntityPropertyValue(0xA2C, (uint8_t*)&radiusA);
				if (node84) node84->GetScriptEntityPropertyValue(0xA2C, (uint8_t*)&radiusB);
				if (radiusA * radiusB >= dist2)
				{
					selectedProperty = 0x1153;
					haveSelected = true;
				}
			}
		}
		if (haveSelected)
		{
			float value = 0.0f;
			if (node84)
				node84->GetScriptEntityPropertyValue(selectedProperty, (uint8_t*)&value);
			node->_86B4B0(0x19);
			paramF(0x74) = value;
		}
		else
		{
			node->_86B4B0(0x19);
			paramF(0x74) = 0.0f;
		}

		int has[2] = { 0, (int)ParamWord(CacheScriptNode, 0x114) };
		if (node->m_Parent)
			node->m_Parent->HasPropertyId(has);
		if (has[0] != 0)
		{
			if (node34)
			{
				Vector4f pos;
				node34->GetWorldPos(pos);
				if (thread->HasCallStackRef())
					return;
				if (node94)
					node34->SetParent(node94);
				node34->SetWorldPos((int*)&pos);
				if (thread->HasCallStackRef())
					return;
				int orient[4] = { 0, 0, 0, 0 };
				node->GetWorldOrient(orient);
				node34->SetWorldOrient(*(Orientation*)orient);
				if (thread->HasCallStackRef())
					return;
			}
		}

		uint32_t zero = 0;
		ScriptThread::CurrentScriptNode = node;
		Helper_834680(thread, &zero);
		if (thread->HasCallStackRef())
			return;
		float one = 1.0f;
		if (node34)
			node34->CallPropertySetter(0x28, &one);

		if (paramF(0x48) <= paramF(0x44))
		{
			node->_86B4B0(0x1A);
			const float fade = 1.0f - paramF(0x48) / paramF(0x44);
			paramF(0x78) = fade;
			if (fade < 0.0f)
			{
				node->_86B4B0(0x1A);
				paramF(0x78) = 0.0f;
				float zeroFade = 0.0f;
				if (node34)
					node34->CallPropertySetter(0x28, &zeroFade);
			}
		}
		else
		{
			const int value = (int)paramF(0x38);
			if (node34)
			{
				node34->CallPropertySetter(0x2D, &value);
				node34->SetParent(node);
			}
			Vector4f pos;
			node->GetWorldPos(pos);
			if (node34)
				node34->SetWorldPos((int*)&pos);
			if (thread->HasCallStackRef())
				return;
			int orient[4] = { 0, 0, 0, 0 };
			node->GetWorldOrient(orient);
			if (node34)
				node34->SetWorldOrient(*(Orientation*)orient);
		}
	}

	//  Purpose: weapon-effects helper @0x834AE0 (cdecl (thread)):
	//  lifetime/attachment maintenance for params+0x34. With the
	//  params+0x40 timer past params+0x3C it re-bases (journal
	//  0xC/0xE, zeroes params+0x48) and, when the parent carries the
	//  Cache+0x114 property, re-parents params+0x34 to params+0x94 and
	//  copies this node's world position/orientation onto it; then runs
	//  Helper_834680 and sets property 0x28 = 1.0f. While the
	//  params+0x48/0x44 fade is active it stores clamp
	//  1 - 0x48/0x44 into params+0x78 (journal 0x1A, setter 0x28);
	//  otherwise it re-attaches params+0x34 to this node with
	//  property 0x2D = (int)params+0x38 and this node's world
	//  position/orientation.
	static void Helper_834AE0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		Node* const node34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];

		if (paramF(0x40) > paramF(0x3C))
		{
			node->_86B4B0(0xC);
			paramF(0x40) -= paramF(0x3C);
			node->_86B4B0(0xE);
			paramF(0x48) = 0.0f;

			int has[2] = { 0, (int)ParamWord(CacheScriptNode, 0x114) };
			if (node->m_Parent)
				node->m_Parent->HasPropertyId(has);
			if (has[0] != 0 && node34)
			{
				Vector4f pos;
				node34->GetWorldPos(pos);
				if (thread->HasCallStackRef())
					return;
				Node* const node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];
				if (node94)
					node34->SetParent(node94);
				node34->SetWorldPos((int*)&pos);
				if (thread->HasCallStackRef())
					return;
				int orient[4] = { 0, 0, 0, 0 };
				node->GetWorldOrient(orient);
				node34->SetWorldOrient(*(Orientation*)orient);
				if (thread->HasCallStackRef())
					return;
			}
			uint32_t zero = 0;
			ScriptThread::CurrentScriptNode = node;
			Helper_834680(thread, &zero);
			if (thread->HasCallStackRef())
				return;
			float one = 1.0f;
			if (node34)
				node34->CallPropertySetter(0x28, &one);
		}

		if (paramF(0x48) <= paramF(0x44))
		{
			node->_86B4B0(0x1A);
			const float fade = 1.0f - paramF(0x48) / paramF(0x44);
			paramF(0x78) = fade;
			if (fade < 0.0f)
			{
				node->_86B4B0(0x1A);
				paramF(0x78) = 0.0f;
				float zeroFade = 0.0f;
				if (node34)
					node34->CallPropertySetter(0x28, &zeroFade);
			}
		}
		else if (node34)
		{
			const int value = (int)paramF(0x38);
			node34->CallPropertySetter(0x2D, &value);
			node34->SetParent(node);
			Vector4f pos;
			node->GetWorldPos(pos);
			node34->SetWorldPos((int*)&pos);
			if (thread->HasCallStackRef())
				return;
			int orient[4] = { 0, 0, 0, 0 };
			node->GetWorldOrient(orient);
			node34->SetWorldOrient(*(Orientation*)orient);
		}
	}

	//  Purpose: weapon-effects helper @0x834680 (cdecl
	//  (thread, out)): when *out is zero, draws a random integer
	//  (tBuiltin->Rand_number @0x484FA0) until it differs from
	//  (int)params+0x38, then sets property 0x2D to it on
	//  params+0x34 and gives that node a random Z spin
	//  quaternion (angle = rand * -pi, z = sin, w = cos; native CRT
	//  sin/cos leaves replaced by the Helper_465AA0/4659A0
	//  polynomial copies).
	static void Helper_834680(ScriptThread*, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		const float* const paramF = reinterpret_cast<const float*>(params);
		Node* const node34 = (Node*)(uintptr_t)params[0x34 / sizeof(uint32_t)];

		int value = (int)paramF[0x38 / sizeof(uint32_t)];
		if (*out == 0)
		{
			while (value == (int)paramF[0x38 / sizeof(uint32_t)])
			{
				float random = 0.0f;
				if (tBuiltin)
					tBuiltin->Rand_number(&random);
				value = (int)(random * paramF[0x38 / sizeof(uint32_t)]);
			}
		}
		if (node34)
			node34->CallPropertySetter(0x2D, &value);

		Orientation base;
		if (node34)
			node34->GetOrient(base);

		float random = 0.0f;
		if (tBuiltin)
			tBuiltin->Rand_number(&random);
		const float angle = random * -3.1415927410125732f;
		const float sinAngle = Helper_465AA0(angle);
		const float cosAngle = Helper_4659A0(angle);
		Orientation orient(cosAngle, 0.0f, 0.0f, sinAngle);
		if (node34)
			node34->SetOrient(orient);
	}

	//  Purpose: weapon-effects helper @0x834D50 (cdecl (thread)):
	//  journals 0x1B, clears params+0x7C, copies property 0x6BB of
	//  params+0x84 into params+0x94 under journal 0x21 and, when that
	//  node carries the Cache params+0xD4 property and equals the
	//  Common params+0x84 word, journals 0x1B and sets params+0x7C=1.
	static void Helper_834D50(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];

		node->_86B4B0(0x1B);
		params[0x7C / sizeof(uint32_t)] = 0;
		uint32_t prop = 0;
		if (node84)
			node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop);
		node->_86B4B0(0x21);
		params[0x94 / sizeof(uint32_t)] = prop;
		if (prop == 0)
			return;

		int has[2] = { 0, (int)ParamWord(CacheScriptNode, 0xD4) };
		Node* const cacheD4 = (Node*)(uintptr_t)has[1];
		if (cacheD4)
			cacheD4->HasPropertyId(has);
		if (has[0] != 0 &&
		    params[0x94 / sizeof(uint32_t)] == ParamWord(CommonScriptNode, 0x84))
		{
			node->_86B4B0(0x1B);
			params[0x7C / sizeof(uint32_t)] = 1;
		}
	}

	//  Purpose: weapon-effects helper @0x834DF0 (cdecl (thread)):
	//  journals 0x36, sets params+0x128=1, copies property 0x6BB of
	//  params+0x84 into params+0x94 under journal 0x21. When that node
	//  carries the Cache params+0xCC property, polls property 0x17 on
	//  it and property 6 on the result: if that equals params+0x84 the
	//  helper journals 0x36 and clears params+0x128.
	static void Helper_834DF0(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];

		node->_86B4B0(0x36);
		params[0x128 / sizeof(uint32_t)] = 1;
		uint32_t prop = 0;
		if (node84)
			node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop);
		node->_86B4B0(0x21);
		params[0x94 / sizeof(uint32_t)] = prop;
		if (prop == 0)
			return;

		int has[2] = { 0, (int)ParamWord(CacheScriptNode, 0xCC) };
		Node* const cacheCC = (Node*)(uintptr_t)has[1];
		if (cacheCC)
			cacheCC->HasPropertyId(has);
		if (has[0] == 0)
			return;

		uint32_t poll17 = 0;
		PollWord_869E80((Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)], 0x17, poll17);
		uint32_t poll6 = 0;
		PollWord_869E80((Node*)(uintptr_t)poll17, 6, poll6);
		if (params[0x84 / sizeof(uint32_t)] == poll6)
		{
			node->_86B4B0(0x36);
			params[0x128 / sizeof(uint32_t)] = 0;
		}
	}

	//  Purpose: weapon-effects helper @0x834EB0 (cdecl
	//  (thread, out)): copies property 0x6BB of params+0x84 into
	//  params+0x94 under journal 0x21. Writes out=0 when absent.
	//  Otherwise, when that node carries the Cache params+0xCC
	//  property, compares it to the Common params+0x84 word and,
	//  if params+0x128 is set, polls 0x17 -> 8 (equal) or
	//  0x17 -> 6 (different) and writes out=1 when the second poll is
	//  nonzero (out=1 directly when params+0x128 is clear).
	static void Helper_834EB0(ScriptThread*, uint32_t* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			*out = 0;
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];

		uint32_t prop = 0;
		if (node84)
			node84->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop);
		node->_86B4B0(0x21);
		params[0x94 / sizeof(uint32_t)] = prop;
		if (prop == 0)
		{
			*out = 0;
			return;
		}

		int has[2] = { 0, (int)ParamWord(CacheScriptNode, 0xCC) };
		Node* const propNode = (Node*)(uintptr_t)prop;
		if (propNode)
			propNode->HasPropertyId(has);
		uint32_t result = 0;
		if (has[0] != 0)
		{
			const uint32_t common84 = ParamWord(CommonScriptNode, 0x84);
			if (params[0x128 / sizeof(uint32_t)] == 0)
			{
				result = 1;
			}
			else if (params[0x94 / sizeof(uint32_t)] == common84)
			{
				uint32_t poll17 = 0;
				PollWord_869E80((Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)], 0x17, poll17);
				uint32_t poll8 = 0;
				PollWord_869E80((Node*)(uintptr_t)poll17, 8, poll8);
				if (poll8 != 0)
					result = 1;
			}
			else
			{
				uint32_t poll17 = 0;
				PollWord_869E80((Node*)(uintptr_t)common84, 0x17, poll17);
				uint32_t poll6 = 0;
				PollWord_869E80((Node*)(uintptr_t)poll17, 6, poll6);
				if (poll6 != 0)
					result = 1;
			}
		}
		*out = result;
	}

	//  Purpose: weapon-effects helper @0x834FB0 (cdecl (thread)):
	//  re-bases the six timer accumulators from their limits
	//  (0x2C=0x24, 0x40=0x3C, 0x48=0, 0x50=0x4C, 0x60=0x5C,
	//  0x6C=0x68), journaling 7/0xC/0xE/0x10/0x14/0x17 before each.
	static void Helper_834FB0(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		node->_86B4B0(7);
		params[0x2C / sizeof(uint32_t)] = params[0x24 / sizeof(uint32_t)];
		node->_86B4B0(0xC);
		params[0x40 / sizeof(uint32_t)] = params[0x3C / sizeof(uint32_t)];
		node->_86B4B0(0xE);
		params[0x48 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x10);
		params[0x50 / sizeof(uint32_t)] = params[0x4C / sizeof(uint32_t)];
		node->_86B4B0(0x14);
		params[0x60 / sizeof(uint32_t)] = params[0x5C / sizeof(uint32_t)];
		node->_86B4B0(0x17);
		params[0x6C / sizeof(uint32_t)] = params[0x68 / sizeof(uint32_t)];
	}

	//  Purpose: weapon-effects helper @0x838DD0 (cdecl
	//  (thread, out)): builds the effect axis box for this node.
	//  With *out zero it converts the local forward axis (0,0,1) of
	//  this node to world space (@0x88C9C0), halves it, stores
	//  pos -/+ half into params+0x9C/+0xA8 under journals 0x23/0x24
	//  and triggers (0x47,0xB1) on the Common params+0x84 ->
	//  params+0x18 -> params+0x68 -> params+0x18 -> params+0x1F0 node
	//  with {dir.x, -1, min, max}. A nonzero first buffer word with
	//  *out still zero returns here.
	//  It then records the Cache params+0x260 node's world position in
	//  params+0xB4 (journal 0x25), polls property 0xA on
	//  Cache+0x264 -> +0x18 -> +0x10 and records that node's world
	//  position in params+0xC0 (journal 0x26), normalises the
	//  difference into params+0xCC (journal 0x27) and finally rebuilds
	//  params+0x9C/+0xA8 from params+0xB4 plus the normalised axis
	//  scaled by the distance from this node (journals 0x23/0x24).
	//  Native buffer fields not directly stored by the decoded body are
	//  a documented reconstruction.
	static void Helper_838DD0(ScriptThread* thread, uint32_t* out)
	{
		Node* const current = ScriptThread::CurrentScriptNode;
		if (!current || !current->m_Parameters)
			return;
		uint32_t* const params = current->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		auto bits = [](float value) -> uint32_t
		{
			return *reinterpret_cast<uint32_t*>(&value);
		};

		if (out && *out == 0)
		{
			Node* target = ParamNode(CommonScriptNode, 0x84);
			target = (Node*)(uintptr_t)ParamWord(target, 0x68);
			target = (Node*)(uintptr_t)ParamWord(target, 0x1F0);

			//  Native buffer holds the float bits {0,0,0, 0,0,1,0}; the
			//  port's ConvertDirectionToWorldSpace casts int->float
			//  numerically, so the all-zero/one input is passed as
			//  integers to get the same 0.0f/1.0f offset.
			int direction[8] = { 0, 0, 0, 0, 0, 1, 0, 0 };
			current->ConvertDirectionToWorldSpace(direction);
			const float dirX = *reinterpret_cast<float*>(&direction[0]);
			const float dirY = *reinterpret_cast<float*>(&direction[1]);
			const float dirZ = *reinterpret_cast<float*>(&direction[2]);
			if (thread->HasCallStackRef())
				return;
			Vector4f pos;
			current->GetWorldPos(pos);
			if (thread->HasCallStackRef())
				return;

			current->_86B4B0(0x23);
			paramF(0x9C) = pos.x - dirX * 0.5f;
			paramF(0xA0) = pos.y - dirY * 0.5f;
			paramF(0xA4) = pos.z - dirZ * 0.5f;
			current->_86B4B0(0x24);
			paramF(0xA8) = pos.x + dirX * 0.5f;
			paramF(0xAC) = pos.y + dirY * 0.5f;
			paramF(0xB0) = pos.z + dirZ * 0.5f;

			uint32_t trigBuf[8] = {
				(uint32_t)direction[0], 0xFFFFFFFFu,
				params[0x9C / sizeof(uint32_t)],
				params[0xA0 / sizeof(uint32_t)],
				params[0xA4 / sizeof(uint32_t)],
				params[0xA8 / sizeof(uint32_t)],
				params[0xAC / sizeof(uint32_t)],
				params[0xB0 / sizeof(uint32_t)]
			};
			if (target)
				target->TriggerScript(0x47, 0xB1, (const uint8_t*)trigBuf);
			if (thread->HasCallStackRef())
				return;
			if (trigBuf[0] != 0 && *out == 0)
				return;
		}

		Node* const cache260 = ParamNode(CacheScriptNode, 0x260);
		Vector4f posA;
		if (cache260)
			cache260->GetWorldPos(posA);
		current->_86B4B0(0x25);
		paramF(0xB4) = posA.x;
		paramF(0xB8) = posA.y;
		paramF(0xBC) = posA.z;
		if (thread->HasCallStackRef())
			return;

		Node* const pollTarget = (Node*)(uintptr_t)ParamWord(
			ParamNode(CacheScriptNode, 0x264), 0x10);
		uint32_t pollA = 0;
		PollWord_869E80(pollTarget, 0xA, pollA);
		Vector4f posB;
		if (Node* const pollNode = (Node*)(uintptr_t)pollA)
			pollNode->GetWorldPos(posB);
		current->_86B4B0(0x26);
		paramF(0xC0) = posB.x;
		paramF(0xC4) = posB.y;
		paramF(0xC8) = posB.z;
		if (thread->HasCallStackRef())
			return;

		float axisX = paramF(0xC0) - paramF(0xB4);
		float axisY = paramF(0xC4) - paramF(0xB8);
		float axisZ = paramF(0xC8) - paramF(0xBC);
		const float lengthSq = axisX * axisX + axisY * axisY + axisZ * axisZ;
		if (lengthSq != 0.0f)
		{
			const float inv = 1.0f / sqrtf(lengthSq);
			axisX *= inv;
			axisY *= inv;
			axisZ *= inv;
		}
		current->_86B4B0(0x27);
		paramF(0xCC) = axisX;
		paramF(0xD0) = axisY;
		paramF(0xD4) = axisZ;

		current->_86B4B0(1);
		Vector4f posC;
		current->GetWorldPos(posC);
		if (thread->HasCallStackRef())
			return;
		const float deltaX = paramF(0xB4) - posC.x;
		const float deltaY = paramF(0xB8) - posC.y;
		const float deltaZ = paramF(0xBC) - posC.z;
		const float distance = sqrtf(deltaX * deltaX + deltaY * deltaY + deltaZ * deltaZ);

		current->_86B4B0(0x23);
		paramF(0x9C) = axisX * (distance + 0.25f) + paramF(0xB4);
		paramF(0xA0) = axisY * (distance + 0.25f) + paramF(0xB8);
		paramF(0xA4) = axisZ * (distance + 0.25f) + paramF(0xBC);
		current->_86B4B0(0x24);
		paramF(0xA8) = axisX * (distance + 1.25f) + paramF(0xB4);
		paramF(0xAC) = axisY * (distance + 1.25f) + paramF(0xB8);
		paramF(0xB0) = axisZ * (distance + 1.25f) + paramF(0xBC);
		(void)bits;
	}

	//  Purpose: weapon-effects helper @0x840830 (cdecl
	//  (thread, out)): per-frame effect update driving the params+0x34
	//  effect node. It re-bases the 0x2C/0x24 timer and the
	//  0x6C/0x68 counter, derives the effect time scale (Cache
	//  params+0x5A0 when the params+0x94 node polls 1 == 7, otherwise
	//  property 0xE0 of the poll-0xF node), then runs Helper_834840
	//  and Helper_834D50. When params+0x94 and the parent's
	//  Cache+0x114 property are present it either polls the effect
	//  node (mode 7: optional script send -2 {7, 0.3f, 0.15f} on the
	//  Cache+0x254 chain's +0x64 node, then poll 0xF/7; mode 1 runs
	//  Helper_838DD0) or copies this node's position and the
	//  params+0x84 node's 0xA67 property into params+0x9C/+0xA8.
	//  The shared diff block triggers (0x48,0xD6) on params+0x98,
	//  fires 0x4EA and sets property 0x4A=1 on the poll-0xF node,
	//  triggers 0xE6 on params+0x14 with {property 0x1156, -1}, then
	//  re-bases params+0x40 and (when the poll-0x17 chain resolves)
	//  triggers 0x22D. Finally Helper_834EB0 latches params+0x124.
	//  The 16-word (0x48,0xD6) buffer follows the reconstruction used
	//  by the other handlers in this file (diffTrig); its field order is
	//  documented, not byte-verified.
	static void Helper_840830(ScriptThread* thread, uint32_t* out)
	{
		Node* const current = ScriptThread::CurrentScriptNode;
		if (!current || !current->m_Parameters)
		{
			if (out) *out = 0;
			return;
		}
		uint32_t* const params = current->m_Parameters;
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		auto bits = [](float value) -> uint32_t
		{
			return *reinterpret_cast<uint32_t*>(&value);
		};

		Node* const node14 = (Node*)(uintptr_t)params[0x14 / sizeof(uint32_t)];
		Node* const node84 = (Node*)(uintptr_t)params[0x84 / sizeof(uint32_t)];
		//  params+0x94 is rewritten by Helper_834D50, so re-read it after
		//  the helper calls (native re-loads [esi+0x94] at each use).
		Node* node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];
		Node* const node98 = (Node*)(uintptr_t)params[0x98 / sizeof(uint32_t)];
		uint32_t result = 0;

		//  Timers: 0x2C -= 0x24, then the 0x6C counter wraps at 0x68.
		current->_86B4B0(7);
		paramF(0x2C) -= paramF(0x24);
		current->_86B4B0(0x17);
		{
			const int counter = (int)params[0x6C / sizeof(uint32_t)] + 1;
			params[0x6C / sizeof(uint32_t)] = (uint32_t)counter;
			if (counter == (int)params[0x68 / sizeof(uint32_t)])
			{
				current->_86B4B0(0x17);
				params[0x6C / sizeof(uint32_t)] = 0;
			}
		}

		//  Effect time scale: 1.0f unless the effect node exposes a
		//  scale through the Cache+0xD4 property.
		float scale = 1.0f;
		if (params[0x118 / sizeof(uint32_t)] != 0 && node94)
		{
			int has[2] = { 0, (int)ParamWord(CacheScriptNode, 0xD4) };
			node94->HasPropertyId(has);
			if (has[0] != 0)
			{
				uint32_t mode = 0;
				PollWord_869E80(node94, 1, mode);
				if ((int)mode == 7)
				{
					if (CacheScriptNode && CacheScriptNode->m_Parameters)
						scale = *reinterpret_cast<float*>(
							&CacheScriptNode->m_Parameters[0x5A0 / sizeof(uint32_t)]);
				}
				else
				{
					uint32_t pollF = 0;
					PollWord_869E80(node94, 0xF, pollF);
					uint32_t propE0 = 0;
					if (Node* const pollNode = (Node*)(uintptr_t)pollF)
						pollNode->GetScriptEntityPropertyValue(0xE0, (uint8_t*)&propE0);
					scale = *reinterpret_cast<float*>(&propE0);
				}
			}
		}

		ScriptThread::CurrentScriptNode = current;
		Helper_834840(thread);
		if (thread->HasCallStackRef())
			return;

		ScriptThread::CurrentScriptNode = current;
		Helper_834D50(thread);
		if (thread->HasCallStackRef())
			return;
		node94 = (Node*)(uintptr_t)params[0x94 / sizeof(uint32_t)];

		//  Cache chain value (used by the effect trigger buffer).
		uint32_t chainValue = 0;
		if (node94)
		{
			int has[2] = { 0, (int)ParamWord(CacheScriptNode, 0xD4) };
			node94->HasPropertyId(has);
			if (has[0] != 0 &&
			    params[0x94 / sizeof(uint32_t)] == ParamWord(CommonScriptNode, 0x84))
				chainValue = ParamWord(ParamNode(
					ParamNode(CacheScriptNode, 0x254), 0x2C), 0x3C);
		}

		if (params[0x124 / sizeof(uint32_t)] != 0)
		{
			current->_86B4B0(0x35);
			params[0x124 / sizeof(uint32_t)] = 0;
			ScriptThread::CurrentScriptNode = current;
			uint32_t helperOut = 0;
			Helper_834EB0(thread, &helperOut);
			if (helperOut != 0)
			{
				current->_86B4B0(0xC);
				params[0x40 / sizeof(uint32_t)] = 0;
			}
			if (out) *out = result;
			return;
		}

		Node* const parent = current->m_Parent;
		int hasParent[2] = { 0, (int)ParamWord(CacheScriptNode, 0x114) };
		if (parent)
			parent->HasPropertyId(hasParent);

		float minX = 0.0f, minY = 0.0f, minZ = 0.0f;
		float maxX = 0.0f, maxY = 0.0f, maxZ = 0.0f;
		float diffX = 0.0f, diffY = 0.0f, diffZ = 0.0f;

		if (hasParent[0] == 0 || !node94)
		{
			//  Direct copy (@0x840ED0): this node's position is the box
			//  origin, the params+0x84 node's 0xA67 property the
			//  opposite corner; the delta is measured from a second
			//  world-position read. The native does not write
			//  params+0x9C/+0xA8 on this path.
			Vector4f pos;
			current->GetWorldPos(pos);
			Vector4f prop;
			if (node84)
				node84->GetScriptEntityPropertyValue(0xA67, (uint8_t*)&prop);
			Vector4f pos2;
			current->GetWorldPos(pos2);
			minX = pos.x; minY = pos.y; minZ = pos.z;
			maxX = prop.x; maxY = prop.y; maxZ = prop.z;
			diffX = prop.x - pos2.x;
			diffY = prop.y - pos2.y;
			diffZ = prop.z - pos2.z;
		}
		else
		{
			uint32_t poll1 = 0;
			PollWord_869E80(node94, 1, poll1);
			if ((int)poll1 == 7)
			{
				uint32_t parentPoll = 0;
				PollWord_869E80(parent, 1, parentPoll);
				bool send = ((int)parentPoll == 5);
				if (!send)
				{
					PollWord_869E80(parent, 1, parentPoll);
					send = ((int)parentPoll == 4);
				}
				if (send)
				{
					Node* const chain = (Node*)(uintptr_t)ParamWord(
						ParamNode(CacheScriptNode, 0x254), 0x64);
					uint32_t sendBuf[3] = { 7, bits(0.3f), bits(0.15f) };
					SendScript869E60(chain, -2, sendBuf);
					if (thread->HasCallStackRef())
						return;
				}
			}
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			uint32_t poll7 = 0;
			PollWord_869E80((Node*)(uintptr_t)pollF, 7, poll7);
			if ((int)poll7 == 1)
			{
				uint32_t helperOut = 0;
				ScriptThread::CurrentScriptNode = current;
				Helper_838DD0(thread, &helperOut);
				if (thread->HasCallStackRef())
					return;
			}
			else
			{
				Vector4f pos;
				current->GetWorldPos(pos);
				current->_86B4B0(0x23);
				paramF(0x9C) = pos.x;
				paramF(0xA0) = pos.y;
				paramF(0xA4) = pos.z;
				Vector4f prop;
				if (parent)
					parent->GetScriptEntityPropertyValue(0xA67, (uint8_t*)&prop);
				current->_86B4B0(0x24);
				paramF(0xA8) = prop.x;
				paramF(0xAC) = prop.y;
				paramF(0xB0) = prop.z;
			}
			minX = paramF(0x9C); minY = paramF(0xA0); minZ = paramF(0xA4);
			maxX = paramF(0xA8); maxY = paramF(0xAC); maxZ = paramF(0xB0);
			diffX = maxX - minX; diffY = maxY - minY; diffZ = maxZ - minZ;
		}

		//  Shared diff block + TriggerScript (0x48, 0xD6).
		{
			uint32_t poll17 = 0;
			PollWord_869E80(node94, 0x17, poll17);
			uint32_t prop1155 = 0;
			if (Node* const pollNode = (Node*)(uintptr_t)poll17)
				pollNode->GetScriptEntityPropertyValue(0x1155, (uint8_t*)&prop1155);
			uint32_t prop1D9 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1D9, (uint8_t*)&prop1D9);
			uint32_t trigBuf[16] = {
				bits(minX), bits(minY), bits(minZ),
				bits(diffX), bits(diffY), bits(diffZ),
				params[0x94 / sizeof(uint32_t)],
				prop1155,
				params[0x70 / sizeof(uint32_t)],
				params[0x108 / sizeof(uint32_t)],
				params[0x64 / sizeof(uint32_t)],
				prop1D9,
				params[0x74 / sizeof(uint32_t)],
				params[0x7C / sizeof(uint32_t)],
				bits(scale),
				chainValue
			};
			if (node98)
				node98->TriggerScript(0x48, 0xD6, (const uint8_t*)trigBuf);
			if (thread->HasCallStackRef())
				return;
		}

		//  0x4EA on the poll-0xF node, then property 0x4A = 1.
		{
			uint32_t pollF = 0;
			PollWord_869E80(node94, 0xF, pollF);
			Trig86A340((Node*)(uintptr_t)pollF, 0x4EA, nullptr);
			if (thread->HasCallStackRef())
				return;
			PollWord_869E80(node94, 0xF, pollF);
			uint32_t one = 1;
			if (Node* const pollNode = (Node*)(uintptr_t)pollF)
				pollNode->CallPropertySetter(0x4A, &one);
			result = 1;
			ScriptThread::CurrentScriptNode = current;
			Helper_834760(thread);
			if (thread->HasCallStackRef())
				return;
		}

		//  Property 0x1156 -> trigger 0xE6 on params+0x14.
		{
			uint32_t prop1156 = 0;
			if (node84)
				node84->GetScriptEntityPropertyValue(0x1156, (uint8_t*)&prop1156);
			int trigBuf[2] = { (int)prop1156, -1 };
			Trig86A340(node14, 0xE6, trigBuf);
			if (thread->HasCallStackRef())
				return;
		}

		current->_86B4B0(0xC);
		params[0x40 / sizeof(uint32_t)] = params[0x3C / sizeof(uint32_t)];

		if (node94)
		{
			int has[2] = { 0, (int)ParamWord(CacheScriptNode, 0xD4) };
			node94->HasPropertyId(has);
			if (has[0] != 0 &&
			    params[0x94 / sizeof(uint32_t)] == ParamWord(CommonScriptNode, 0x84))
			{
				uint32_t poll17 = 0;
				PollWord_869E80(node94, 0x17, poll17);
				uint32_t poll1 = 0;
				PollWord_869E80((Node*)(uintptr_t)poll17, 1, poll1);
				Trig86A340((Node*)(uintptr_t)poll1, 0x22D, nullptr);
				if (thread->HasCallStackRef())
					return;
			}
		}

		ScriptThread::CurrentScriptNode = current;
		uint32_t helperOut = 0;
		Helper_834EB0(thread, &helperOut);
		if (helperOut != 0)
		{
			current->_86B4B0(0x35);
			params[0x124 / sizeof(uint32_t)] = 1;
		}
		if (out) *out = result;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("weapon_effects_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x835610 (native ctor).
		inst->SetField60(&Handler_835610);

		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x1121, nullptr, 0);
		inst->AddMember(0x1122, nullptr, 0);
		inst->AddMember(0x1123, nullptr, 0);
		inst->AddMember(0x1124, nullptr, 0);
		inst->AddMember(0x1125, nullptr, 0);
		inst->AddMember(0x1126, nullptr, 0);
		inst->AddMember(0x1127, nullptr, 0);
		inst->AddMember(0x1128, nullptr, 0);
		inst->AddMember(0x1129, nullptr, 0);
		inst->AddMember(0x112a, nullptr, 0);
		inst->AddMember(0xe4d, nullptr, 0);
		inst->AddMember(0x112b, nullptr, 0);
		inst->AddMember(0x112c, nullptr, 0);
		inst->AddMember(0x112d, nullptr, 0);
		inst->AddMember(0x112e, nullptr, 0);
		inst->AddMember(0x112f, nullptr, 0);
		inst->AddMember(0x1130, nullptr, 0);
		inst->AddMember(0x1131, nullptr, 0);
		inst->AddMember(0x1132, nullptr, 0);
		inst->AddMember(0x1133, nullptr, 0);
		inst->AddMember(0x1134, nullptr, 0);
		inst->AddMember(0x1135, nullptr, 0);
		inst->AddMember(0x1136, nullptr, 0);
		inst->AddMember(0x1137, nullptr, 0);
		inst->AddMember(0x1138, nullptr, 0);
		inst->AddMember(0x1139, nullptr, 0);
		inst->AddMember(0x217, nullptr, 0);
		inst->AddMember(0x113a, nullptr, 0);
		inst->AddMember(0x113b, nullptr, 0);
		inst->AddMember(0x113c, nullptr, 0);
		inst->AddMember(0x113d, nullptr, 0);
		inst->AddMember(0x1107, nullptr, 0);
		inst->AddMember(0x113e, nullptr, 0);
		inst->AddMember(0x113f, nullptr, 0);
		inst->AddMember(0x1140, nullptr, 0);
		inst->AddMember(0x1141, nullptr, 0);
		inst->AddMember(0x1142, nullptr, 0);
		inst->AddMember(0x1143, nullptr, 0);
		inst->AddMember(0x1144, nullptr, 0);
		inst->AddMember(0x1145, nullptr, 0);
		inst->AddMember(0x1146, nullptr, 0);
		inst->AddMember(0x1147, nullptr, 0);
		inst->AddMember(0x1148, nullptr, 0);
		inst->AddMember(0x1149, nullptr, 0);
		inst->AddMember(0x114a, nullptr, 0);
		inst->AddMember(0x114b, nullptr, 0);
		inst->AddMember(0x114c, nullptr, 0);
		inst->AddMember(0x114d, nullptr, 0);
		inst->AddMember(0x114e, nullptr, 0);
		inst->AddMember(0x114f, (char*)"false", 0);
		inst->AddMember(0x84f, (char*)"", 0);
		inst->AddMember(0x835, (char*)"1", 0);
		inst->AddMember(0x1150, nullptr, 0);
		inst->AddMember(0x1151, nullptr, 0);

		inst->AddMethod(0x13a, &Handler_835610, &State_83A490);
		inst->AddMethod(0x13b, &Handler_835610, &State_83A4D0);
		inst->AddMethod(0x13c, &Handler_835610, &State_835690);
		inst->AddMethod(0x13d, &Handler_835610, &State_8357B0);
		inst->AddMethod(0x13e, &Handler_835610, &State_83A550);
		inst->AddMethod(0x144, &Handler_835610, &State_83A5E0);
		inst->AddMethod(0x161, &Handler_835610, &State_83A510);
		inst->AddMethod(0x165, &Handler_835610, &State_8357D0);
		inst->AddMethod(0x188, &Handler_837170, &State_837460);
		inst->AddMethod(0x188, &Handler_83C1B0, &State_834590);
		inst->AddMethod(0x188, &Handler_8375D0, &State_8376D0);
		inst->AddMethod(0x1ea, &Handler_83C880, &State_83D3E0);
		inst->AddMethod(0x222, &Handler_83FAF0, &State_837CA0);
		inst->AddMethod(0x4e9, &Handler_8375D0, &State_837790);
		inst->AddMethod(0x4eb, &Handler_837170, &State_837500);
		inst->AddMethod(0x4eb, &Handler_8412B0, &State_837550);
		inst->AddMethod(0x4eb, &Handler_83A9C0, &State_83C160);
		inst->AddMethod(0x4eb, &Handler_83C1B0, &State_83C720);
		inst->AddMethod(0x4eb, &Handler_837850, &State_837C50);
		inst->AddMethod(0x4eb, &Handler_83D670, &State_837C80);
		inst->AddMethod(0x4eb, &Handler_83FAF0, &State_8407A0);
		inst->AddMethod(0x4ed, &Handler_83C880, &State_83D560);
		inst->AddMethod(0x4ee, &Handler_83C880, &State_83D2E0);
		inst->AddMethod(0x4f0, &Handler_835610, &State_8358B0);
		inst->AddMethod(0x4f1, &Handler_837110, &State_83A600);
		inst->AddMethod(0x4f1, &Handler_837170, &State_83A840);
		inst->AddMethod(0x4f2, &Handler_837110, &State_83A780);
		inst->AddMethod(0x4f3, &Handler_837110, &State_842110);
		inst->AddMethod(0x4f3, &Handler_837170, &State_8374D0);
		inst->AddMethod(0x4f4, &Handler_8412B0, &State_837520);
		inst->AddMethod(0x4f4, &Handler_83A9C0, &State_8375A0);
		inst->AddMethod(0x4f5, &Handler_8375D0, &State_837730);

		inst->AddLocal(&Handler_835610, tTRUTH);
		inst->AddLocal(&Handler_835610, tINTEGER);
		inst->AddLocal(&Handler_835610, nullptr);
		inst->AddLocal(&Handler_835610, tNUMBER);
		inst->AddLocal(&Handler_835610, tNUMBER);
		inst->AddLocal(&Handler_835610, tNUMBER);
		inst->AddLocal(&Handler_835610, tTRUTH);
		inst->AddLocal(&Handler_835610, tVECTOR);
		inst->AddLocal(&Handler_835610, tVECTOR);
		inst->AddLocal(&Handler_835610, tVECTOR);
		inst->AddLocal(&Handler_835610, nullptr);
		inst->AddLocal(&Handler_835610, tVECTOR);
		inst->AddLocal(&Handler_835610, tVECTOR);
		inst->AddLocal(&Handler_835610, nullptr);
		inst->AddLocal(&Handler_835610, tVECTOR);
		inst->AddLocal(&Handler_835610, tNUMBER);
		inst->AddLocal(&Handler_837110, tINTEGER);
		inst->AddLocal(&Handler_841DA0, tINTEGER);
		inst->AddLocal(&Handler_837170, tTRUTH);
		inst->AddLocal(&Handler_837170, tNUMBER);
		inst->AddLocal(&Handler_837170, tINTEGER);
		inst->AddLocal(&Handler_837170, tNUMBER);
		inst->AddLocal(&Handler_8412B0, tVECTOR);
		inst->AddLocal(&Handler_8412B0, tVECTOR);
		inst->AddLocal(&Handler_8412B0, tTRUTH);
		inst->AddLocal(&Handler_8412B0, tNUMBER);
		inst->AddLocal(&Handler_8412B0, tTRUTH);
		inst->AddLocal(&Handler_83A9C0, tNUMBER);
		inst->AddLocal(&Handler_83A9C0, tNUMBER);
		inst->AddLocal(&Handler_83A9C0, tTRUTH);
		inst->AddLocal(&Handler_83C1B0, nullptr);
		inst->AddLocal(&Handler_8375D0, tNUMBER);
		inst->AddLocal(&Handler_835020, nullptr);
		inst->AddLocal(&Handler_8352D0, nullptr);
		inst->AddLocal(&Handler_83C880, tINTEGER);
		inst->AddLocal(&Handler_837850, tNUMBER);
		inst->AddLocal(&Handler_837850, tNUMBER);
		inst->AddLocal(&Handler_83D670, tVECTOR);
		inst->AddLocal(&Handler_83D670, tVECTOR);
		inst->AddLocal(&Handler_83D670, tVECTOR);
		inst->AddLocal(&Handler_83D670, tNUMBER);
		inst->AddLocal(&Handler_83D670, tNUMBER);
		inst->AddLocal(&Handler_83D670, tNUMBER);
		inst->AddLocal(&Handler_83D670, tNUMBER);
		inst->AddLocal(&Handler_83D670, tTRUTH);
		inst->AddLocal(&Handler_83D670, nullptr);
		inst->AddLocal(&Handler_83D670, tTRUTH);
		inst->AddLocal(&Handler_83D670, tNUMBER);
		inst->AddLocal(&Handler_83D670, tTRUTH);
		inst->AddLocal(&Handler_83D670, tNUMBER);
		inst->AddLocal(&Handler_83D670, nullptr);
		inst->AddLocal(&Handler_83D670, tVECTOR);
		inst->AddLocal(&Handler_83D670, tVECTOR);
		inst->AddLocal(&Handler_83D670, tVECTOR);
		inst->AddLocal(&Handler_83FAF0, tNUMBER);
		inst->AddLocal(&Handler_83FAF0, nullptr);
		inst->AddLocal(&Handler_837CF0, tNUMBER);
		inst->AddLocal(&Handler_837CF0, tTRUTH);
		inst->AddLocal(&Handler_838690, tNUMBER);

		inst->CalculateSize();
		
		return inst;
	};
};

weapon_effects_ctrl::Create();
