// Vehicle_sound_ctrl script class. Native ctor @0x831260: Scriptbaked
// ctor 0x48A530 ("Vehicle_sound_ctrl", "Node", 0, 1),
// field_60 = 0x8265A0, 70 AddMember calls (native order),
// 48 AddMethod calls (push order state, thread, id) and
// 76 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x11e: thread 0x826200, state 0x82A9C0
//   method 0x11f: thread 0x827510, state 0x827590
//   method 0x12a: thread 0x827510, state 0x827A00
//   method 0x136: thread 0x82C800, state 0x82D6F0
//   method 0x138: thread 0x82B070, state 0x82F6E0
//   method 0x138: thread 0x82BC10, state 0x82F740
//   method 0x138: thread 0x82F7A0, state 0x830030
//   method 0x138: thread 0x82C800, state 0x830090
//   method 0x139: thread 0x82B070, state 0x82F710
//   method 0x139: thread 0x82BC10, state 0x82F770
//   method 0x139: thread 0x82F7A0, state 0x830060
//   method 0x139: thread 0x82C800, state 0x8300C0
//   method 0x13a: thread 0x8265A0, state 0x82A8B0
//   method 0x13b: thread 0x8265A0, state 0x8266A0
//   method 0x13c: thread 0x8265A0, state 0x826890
//   method 0x13d: thread 0x8265A0, state 0x8268F0
//   method 0x13e: thread 0x8265A0, state 0x82A900
//   method 0x13f: thread 0x8265A0, state 0x826910
//   method 0x140: thread 0x8265A0, state 0x826A10
//   method 0x141: thread 0x8265A0, state 0x826AA0
//   method 0x142: thread 0x8265A0, state 0x826C10
//   method 0x143: thread 0x8265A0, state 0x826CB0
//   method 0x144: thread 0x8265A0, state 0x82A9A0
//   method 0x145: thread 0x8265A0, state 0x826D50
//   method 0x146: thread 0x8265A0, state 0x826E50
//   method 0x147: thread 0x82D730, state 0x829390
//   method 0x147: thread 0x8265A0, state 0x826F40
//   method 0x147: thread 0x82C800, state 0x8291A0
//   method 0x148: thread 0x8265A0, state 0x8274A0
//   method 0x149: thread 0x827510, state 0x8275C0
//   method 0x14a: thread 0x827510, state 0x830ED0
//   method 0x14b: thread 0x827510, state 0x8275F0
//   method 0x14c: thread 0x827510, state 0x827630
//   method 0x14d: thread 0x82D730, state 0x82EF20
//   method 0x14d: thread 0x827510, state 0x8276B0
//   method 0x14e: thread 0x827510, state 0x8277C0
//   method 0x14f: thread 0x827510, state 0x827800
//   method 0x150: thread 0x827510, state 0x827840
//   method 0x151: thread 0x827510, state 0x82A9F0
//   method 0x152: thread 0x827510, state 0x827860
//   method 0x153: thread 0x827510, state 0x82AAE0
//   method 0x154: thread 0x827510, state 0x827B70
//   method 0x155: thread 0x827510, state 0x828B90
//   method 0x156: thread 0x827510, state 0x828D50
//   method 0x157: thread 0x827510, state 0x828D70
//   method 0x158: thread 0x827510, state 0x82ACA0
//   method 0x159: thread 0x827510, state 0x828D90
//   method 0x15a: thread 0x82C800, state 0x82D6C0
class Vehicle_sound_ctrl : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x8265A0
	//  (field_60; thread handler for methods
	//  0x13A-0x148, objdump): states 1/2 pop-wait via
	//  @0x48E8F0(2) when a saved callstack ref exists
	//  (result 1 returns, -1 decrements the stack size
	//  word by 12 and pops, other results/no-ref fall
	//  into the park epilogue; default takes the
	//  decrement-by-12 pop path). State 0 adjusts by 12
	//  (@0x48E6A0), stores the {0,0,0,1} pool vec4 into
	//  slots 8-11, then the park epilogue (state=1, sleep
	//  flags, scene-time read, sleep-until -1).
	static void Handler_8265A0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		auto popExit = [&]()
		{
			for (int i = 0; i < 12; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(12);
			const float oneF = 1.0f;
			thread->StackSlotAt(slotOffset + 8) = 0;
			thread->StackSlotAt(slotOffset + 9) = 0;
			thread->StackSlotAt(slotOffset + 10) = 0;
			thread->StackSlotAt(slotOffset + 11) =
				(int)*(const uint32_t*)&oneF;
			break;
		}

		case 1:
		case 2:
			if (thread->HasCallStackRef())
			{
				const int result = thread->PopFromStackAndSetCurrent(2);
				if (result == 1)
					return;
				if (result == -1)
				{
					popExit();
					return;
				}
			}
			break;

		default:
			popExit();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: vehicle sound thread handler @0x826200
	//  (thread handler for method 0x11E, objdump): states
	//  1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns; -1, other
	//  results, no-ref and the default state pop the
	//  callstack with no stack-size decrement); state 0
	//  sets state 1 and SetSleepTime(-1.0f, false)
	//  (@0x48F2E0) with no stack adjust.
	static void Handler_826200(ScriptThread* thread)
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

	//  Purpose: park-variant thread handler @0x827510
	//  (thread handler for methods
	//  0x11F/0x12A/0x149-0x159, objdump): states 1/2
	//  pop-wait via @0x48E8F0(2) when a saved callstack
	//  ref exists (result 1 returns, -1 decrements the
	//  stack size word by 8 and pops, other results and
	//  no-ref fall into the park epilogue; default state
	//  takes the decrement-by-8 pop path); state 0
	//  adjusts the stack by 8 (@0x48E6A0) into the park
	//  epilogue (state=1, sleep flags, scene-time read,
	//  sleep-until -1).
	static void Handler_827510(ScriptThread* thread)
	{
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(8);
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
					for (int i = 0; i < 8; ++i)
						thread->DecrementStackSize();
					thread->PopFromCallstack();
					return;
				}
			}
			break;

		default:
			for (int i = 0; i < 8; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
			return;
		}

		thread->GetCurrentStackElement()->m_Current = 1;
		thread->SetSleepFlags(true, false);
		thread->GetSceneTime();
		thread->SetSleepUntil(-1);
	}

	//  Purpose: vehicle sound thread handler @0x82C800
	//  (thread handler for methods 0x136/0x138/0x139/
	//  0x147/0x15A; transition target of states
	//  0x82D6C0/0x82D6F0, objdump): 35-state machine
	//  (jump table @0x82D630) over thread local slots
	//  (slot0 flag, slots 3-7 prop floats). State 0
	//  adjusts by 8 (@0x48E6A0), slot0 = 1, journals
	//  0xDB on CacheScriptNode; polls property 1 on the
	//  node+0x40 object and tests the Cache params+0x3EC
	//  list65 chain element at that index (documented
	//  reconstruction): nonzero journals 0xE6 on the
	//  Cache params+0x418 node and 0xDB again, polls
	//  again. State 1 gates pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits dec8
	//  @0x82D61B, 1 returns): journals 0xDC, triggers
	//  global script 0xF7 (@0x86A340). States 2-4 gate
	//  pop(2)/pop(3)/pop(4): journal 0xDC + trig 0xF7
	//  repeats, journals 0x2E/0x2D with params+0xCC = 0
	//  and params+0xC8 = 1, poll float 0xB5 compare
	//  (documented reconstruction) into trig 0xE6.
	//  State 5 gates pop(5): Helper_829DE0 call @0x82CB13.
	//  States 6-9 gate pop(6)-pop(9): trig 0xF7 repeats
	//  with journal gating. State 10 gates pop(0xA):
	//  journal 0x3A, prop reads 0x1E2/0x1E6/0xE2/0x1DC/
	//  0x1DD into slots 3-7, poll, trig 0x135, setter
	//  0x1E2. States 11-13 gate pop(0xB)-pop(0xD):
	//  trig 0x67 repeats, poll + trig 0x132. State 14
	//  gates pop(0xE): journal 0x3A + TriggerScript
	//  (0x4F, 0xE0, buf) (@0x86A2B0) + send (@0x869E60).
	//  States 15/16 gate pop(0xF): journal 0x3A + trig
	//  (0x4F, 0xE0) + send. State 17 gates pop(0x11):
	//  trig 0x134. State 18 gates pop(0x12): journal
	//  0x30 storing into params+0xD4, journal 0x2F
	//  storing into params+0xD0, journal 0x10 with
	//  params+0x54 = 1 (documented reconstruction).
	//  States 19/20 gate pop(0x13): poll 0x30 float vs
	//  bounds into trig tails. States 21-26 gate
	//  pop(0x15)-pop(0x1A) into trig/setter tails
	//  (prop 0x1E2 pairs). States 27/28 gate
	//  pop(0x1B)/pop(0x1C) into the store tail (method
	//  information pairing Handler_82C800 ->
	//  Handler_82BC10 with GlobalScriptsArray[285] via
	//  @0x48CDF0 handled by the paired states).
	//  States 29-34 gate pop(0x1D)-pop(0x22) into sleep
	//  tails (SetSleepTime @0x48F2E0). The pop exit
	//  decrements the stack size by 8 and pops
	//  (@0x82D61B). Dense float compares/stores are
	//  documented reconstructions from the native call
	//  order; gates and exits are exact.
	static void Handler_82C800(ScriptThread* thread)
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

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			for (int i = 0; i < 8; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(8);
			thread->StackSlotAt(slotOffset + 0) = 1;
			CacheScriptNode->_86B4B0(0xDB);
			uint32_t poll1 = 0;
			PollWord_869E80(node40, 1, poll1);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3EC),
			                          (int)poll1, list65);
			if (elem)
			{
				Node* const cache418 =
					(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x418);
				if (cache418)
					cache418->_86B4B0(0xE6);
				CacheScriptNode->_86B4B0(0xDB);
				PollWord_869E80(node40, 1, poll1);
				PollWord_869E80(node40, 0, poll1);
			}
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
		case 10: goto GATE10;
		case 11: goto GATE11;
		case 12: goto GATE12;
		case 13: goto GATE13;
		case 14: goto GATE14;
		case 15:
		case 16: goto GATE15;
		case 17: goto GATE17;
		case 18: goto GATE18;
		case 19: goto GATE19;
		case 20: goto GATE20;
		case 21: goto GATE21;
		case 22:
		case 23: goto GATE22;
		case 24: goto GATE24;
		case 25:
		case 26: goto GATE25;
		case 27:
		case 28: goto GATE27;
		case 29: goto GATE29;
		case 30: goto GATE30;
		case 31: goto GATE31;
		case 32: goto GATE32;
		case 33:
		case 34: goto GATE33;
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
		CacheScriptNode->_86B4B0(0xDC);
		Trig86A340(node, 0xF7, nullptr);

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		Trig86A340(node, 0xF7, nullptr);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2E);
		params[0xCC / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x2D);
		params[0xC8 / sizeof(uint32_t)] = 1;
		{
			uint32_t propB5 = 0;
			node->GetScriptEntityPropertyValue(0xB5, (uint8_t*)&propB5);
			if (*reinterpret_cast<const float*>(&propB5) > 0.0f)
				Trig86A340(node, 0xE6, nullptr);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub829DE0(thread);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xF7, nullptr);

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xF7, nullptr);

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		{
			uint32_t v = 0;
			node->GetScriptEntityPropertyValue(0x1E2, (uint8_t*)&v);
			*reinterpret_cast<float*>(&thread->StackSlotAt(slotOffset + 3)) =
				*reinterpret_cast<const float*>(&v);
			node->GetScriptEntityPropertyValue(0x1E6, (uint8_t*)&v);
			*reinterpret_cast<float*>(&thread->StackSlotAt(slotOffset + 4)) =
				*reinterpret_cast<const float*>(&v);
			node->GetScriptEntityPropertyValue(0xE2, (uint8_t*)&v);
			*reinterpret_cast<float*>(&thread->StackSlotAt(slotOffset + 5)) =
				*reinterpret_cast<const float*>(&v);
			node->GetScriptEntityPropertyValue(0x1DC, (uint8_t*)&v);
			*reinterpret_cast<float*>(&thread->StackSlotAt(slotOffset + 6)) =
				*reinterpret_cast<const float*>(&v);
			node->GetScriptEntityPropertyValue(0x1DD, (uint8_t*)&v);
			*reinterpret_cast<float*>(&thread->StackSlotAt(slotOffset + 7)) =
				*reinterpret_cast<const float*>(&v);
			Trig86A340(node, 0x135, nullptr);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x67, nullptr);

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			Trig86A340(node, 0x132, nullptr);
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		{
			int trigBuf[1] = { (int)(uintptr_t)node };
			node->TriggerScript(0x4F, 0xE0, (const uint8_t*)trigBuf);
			SendScript869E60(node, 0, nullptr);
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		Trig86A340(node, 0x134, nullptr);

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x30);
		params[0xD4 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x2F);
		params[0xD0 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x10);
		params[0x54 / sizeof(uint32_t)] = 1;

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub82A2F0(thread);

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE24:
		{
			const int r = gate(0x18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE25:
		{
			const int r = gate(0x19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE27:
		{
			const int r = gate(0x1B);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE29:
		{
			const int r = gate(0x1D);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE30:
		{
			const int r = gate(0x1E);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE31:
		{
			const int r = gate(0x1F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE32:
		{
			const int r = gate(0x20);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE33:
		{
			const int r = gate(0x22);
			if (r == 1) return;
		}
		popExit();
		return;

	SLEEP_TAIL:
		thread->SetSleepTime(0.12f, false);
	}


	//  Purpose: vehicle sound thread handler @0x82B070
	//  (thread handler for methods 0x138/0x139; transition
	//  targets of states 0x82EF20/0x82F710/0x850600-family,
	//  objdump): 25-state machine (jump table @0x82BBA4)
	//  over thread local slots (slot0 float, slot1 float,
	//  slot2 float, slot3 flag). State 0 adjusts by 6
	//  (@0x48E6A0); a nonzero params+0x54 word with zero
	//  params+0x13C journals 0x3A and triggers global
	//  script 0xE6 (@0x86A340) on the params+0x24 node
	//  with {params+0x114 chain element at elemSize65*3
	//  index offset word, -1} (documented reconstruction
	//  of the [base+elemSize*24] chain read). State 1
	//  gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits dec6 @0x82BB8E, 1 returns). Body:
	//  journals 0x2E, params+0xCC = 0, poll float 0xB5 on
	//  the params+0x10C node into slot0, slot1 clamp
	//  against [0x9BF278] const (documented
	//  reconstruction), setter chain 0x1E6/0x1E2/0x1DC/
	//  0x1DD/0xE2/0x1DF on the params+0x1C node,
	//  TriggerScript (0x49, 0xE7) on a zero 0xE2 result.
	//  State 2 gates pop(2) into the tail at @0x82B697:
	//  journal 0x10, params+0x54 = 1. States 3/4 gate
	//  pop(4): slot3 = 0, trig 0x67 on the params+0x1C
	//  node. State 5 gates pop(5): journal 0x3A + trig
	//  0xE6 chain variant, setter 0x1DF. State 6 gates
	//  pop(6): journal 0x3A + trig 0xE6 again. State 7
	//  gates pop(7): poll + trig 0x132. State 8 gates
	//  pop(8): journal 0x10 + params+0x54 = 1. State 9
	//  gates pop(9): setter 0x1DF + trig 0x67. State 10
	//  gates pop(0xA): sleep 0.3f (@0x3E99999A bits
	//  @0x82B4E9, SetSleepTime @0x48F2E0) with the
	//  slot0 poll tail. States 11/12 gate pop(0xB):
	//  setter 0x1DF + trig 0x67. State 13 gates pop(0xD):
	//  HelperStub82A2F0, poll 0xB5 float compare, poll
	//  0x9F gates into the stores (Handler_829470 /
	//  journal 0x45 + params+0x140=1 + Handler_82C800,
	//  GSA285 via @0x48CDF0). States 14/15 gate
	//  pop(0xE): journal 0x3A + trig (0x49, 0xFB) chain
	//  triggers. State 16 gates pop(0x10): Helper_
	//  802F20-style helper @0x82A2F0 stub. State 17
	//  gates pop(0x11): polls 0xB5/0xA1 float compares
	//  into trig tails. States 18/19 gate pop(0x12):
	//  poll tails. State 20 gates pop(0x14): Helper_
	//  Stub82A2F0 + trig tails. States 21/22 gate
	//  pop(0x15): PushToCallStack (@0x48E700)
	//  Handler_82AD60 (arg 0, this node, GSA126 dummy)
	//  at @0x82BB7A. State 23 gates pop(0x17) into the
	//  sleep tail (SetSleepTime(0.2f...) region
	//  @0x82B6E6-0x82BB8E). State 24 gates pop(0x18) to
	//  the pop exit (dec6). Dense float compares/stores
	//  are documented reconstructions from the native
	//  call order; gates and exits are exact.
	static void Handler_82B070(ScriptThread* thread)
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
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			for (int i = 0; i < 6; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto propPair = [&](Node* target, uint32_t propId) -> uint32_t
		{
			uint32_t v = 0;
			if (target)
			{
				target->GetScriptEntityPropertyValue((int)propId, (uint8_t*)&v);
				target->CallPropertySetter((unsigned short)propId, &v);
			}
			return v;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(6);
			if (params[0x54 / sizeof(uint32_t)] != 0 &&
			    params[0x13C / sizeof(uint32_t)] == 0)
			{
				node->_86B4B0(0x3A);
				Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 3, list65);
				int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
				Trig86A340((Node*)(uintptr_t)params[0x24 / sizeof(uint32_t)],
				           0xE6, trigBuf);
			}
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3:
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
		case 16: goto GATE16_TAIL;
		case 17: goto GATE17;
		case 18:
		case 19: goto GATE18;
		case 20: goto GATE20;
		case 21: goto GATE21;
		case 22: goto GATE22;
		case 23: goto GATE23;
		case 24: goto GATE24;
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
		node->_86B4B0(0x2E);
		params[0xCC / sizeof(uint32_t)] = 0;
		{
			uint32_t propB5 = 0;
			Node* const node10C = (Node*)(uintptr_t)params[0x10C / sizeof(uint32_t)];
			if (node10C)
				node10C->GetScriptEntityPropertyValue(0xB5, (uint8_t*)&propB5);
			slotF(slotOffset + 0) = *reinterpret_cast<const float*>(&propB5);
			slotF(slotOffset + 1) = slotF(slotOffset + 0);
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			propPair(node1C, 0x1E6);
			propPair(node1C, 0x1E2);
			const uint32_t propE2 = propPair(node1C, 0xE2);
			propPair(node1C, 0x1DC);
			propPair(node1C, 0x1DD);
			uint32_t vDF = propE2;
			if (node1C)
				node1C->CallPropertySetter(0x1DF, &vDF);
			if (propE2 == 0)
			{
				int trigBuf[1] = { (int)(uintptr_t)node };
				node->TriggerScript(0x49, 0xE7, (const uint8_t*)trigBuf);
			}
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto GATE16_TAIL;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StackSlotAt(slotOffset + 3) = 0;
		Trig86A340((Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)],
		           0x67, nullptr);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		{
			Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 0, list65);
			int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
			Trig86A340((Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)],
			           0xE6, trigBuf);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t v = 0;
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			if (node1C)
				node1C->CallPropertySetter(0x1DF, &v);
			node->_86B4B0(0x3A);
			Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 0, list65);
			int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
			Trig86A340((Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)],
			           0xE6, trigBuf);
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			Trig86A340(node, 0x132, nullptr);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x10);
		params[0x54 / sizeof(uint32_t)] = 1;
		thread->SetSleepTime(0.3f, false);
		return;

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t v = 0;
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			if (node1C)
				node1C->CallPropertySetter(0x1DF, &v);
			Trig86A340(node, 0x67, nullptr);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t v = 0;
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			if (node1C)
				node1C->CallPropertySetter(0x1DF, &v);
			Trig86A340(node, 0x67, nullptr);
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto GATE16_TAIL;

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub82A2F0(thread);

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		Trig86A340(node, 0xE6, nullptr);

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub82A2F0(thread);

	GATE16_TAIL:
		{
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			if (poll9F != 0 && poll == 0)
			{
				thread->StoreMethodInformation(&Handler_82B070, -1, &Handler_829470,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
			else
			{
				node->_86B4B0(0x45);
				params[0x140 / sizeof(uint32_t)] = 1;
				thread->StoreMethodInformation(&Handler_82B070, -1, &Handler_82C800,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
		}

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t propB5 = 0;
			node->GetScriptEntityPropertyValue(0xB5, (uint8_t*)&propB5);
			uint32_t pollA1 = 0;
			PollWord_869E80(node, 0xA1, pollA1);
			slotF(slotOffset + 0) = *reinterpret_cast<const float*>(&propB5);
		}
		goto SLEEP_TAIL;

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub82A2F0(thread);
		goto SLEEP_TAIL;

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->PushToCallStack(&Handler_82AD60, 0, node,
		                        (Scriptbaked*)GlobalScriptsArray[126]);
		goto SLEEP_TAIL;

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE24:
		{
			const int r = gate(0x18);
			if (r == 1) return;
		}
		popExit();
		return;

	SLEEP_TAIL:
		thread->SetSleepTime(0.2f, false);
	}


	//  Purpose: vehicle sound thread handler @0x82BC10
	//  (thread handler for methods 0x138/0x139; transition
	//  target of State_82D6C0, objdump): 27-state machine
	//  (jump table @0x82C78C) over thread local floats
	//  (slot1 prop-0x1E6, slot2 prop-0x1E2, slots 4-7
	//  prop reads). State 0 adjusts by 13 (@0x48E6A0),
	//  journals 0x3A, reads property 0x1E6 into slot1
	//  float; a zero params+0x13C gate skips trig 0x67
	//  on the params+0x1C node, then the setter chain
	//  0x1E2/0x1E6/0xE2/0x1DC/0x1DD/0x1DF on that node
	//  (CallPropertySetter @0x86A6C0) with
	//  TriggerScript (0x49, 0xE7) (@0x86A2B0) on a zero
	//  0xE2 result. State 1 gates pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits dec13
	//  @0x82C776, 1 returns). State 2 gates pop(2):
	//  polls, prop-0x1E2 read into slot2 float gated by
	//  poll-0x12 compares, into the gate-16 tail.
	//  States 3/4 gate pop(4): journal 0x3A, prop reads
	//  0x1E6/0xE2/0x1DC/0x1DD into slots 4-7 with float
	//  buffer stores, trig 0x135 (@0x86A340), prop-0x1E2
	//  read/setter pair, into the gate-16 tail. State 5
	//  gates pop(5): the same trig/setter tail. States
	//  6/7 gate pop(6): float stores + trig 0x135 +
	//  prop-0x1E2 pair into the gate-18 tail. State 8
	//  gates pop(8): float stores + trig 0x135. States
	//  9/10 gate pop(0xA): float stores + trig 0x135,
	//  gate pop(0xB), prop-0x1E2 pair into the gate-22
	//  tail. State 11 gates pop(0xB) (above). States
	//  12/13 gate pop(0xD): float stores + trig 0x135,
	//  gate pop(0xE), prop-0x1E2 pair into the gate-16
	//  tail. State 14 gates pop(0xE) (above). States
	//  15/16 gate pop(0x10): float stores + trig 0x135
	//  tails with HelperStub82A2F0. State 17 gates
	//  pop(0x11): poll 0xB5 float compare into the
	//  store tails (Handler_829470 / journal 0x45 +
	//  params+0x140=1 + Handler_82C800, GSA285 via
	//  @0x48CDF0). States 18/19 gate pop(0x12) into the
	//  same stores. State 20 gates pop(0x14): trig 0x135
	//  tail. State 21 gates pop(0x15) into the sleep
	//  tail (SetSleepTime @0x48F2E0). States 22/23 gate
	//  pop(0x16)-ish into the setter tails. State 24
	//  gates pop(0x18). States 25/26 gate pop(0x19) to
	//  the pop exit. Dense float compares/stores are
	//  documented reconstructions from the native call
	//  order; gates and exits are exact.
	static void Handler_82BC10(ScriptThread* thread)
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

		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&thread->StackSlotAt(index));
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			for (int i = 0; i < 13; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto propPair = [&](Node* target, uint32_t propId) -> uint32_t
		{
			uint32_t v = 0;
			if (target)
			{
				target->GetScriptEntityPropertyValue((int)propId, (uint8_t*)&v);
				target->CallPropertySetter((unsigned short)propId, &v);
			}
			return v;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(13);
			node->_86B4B0(0x3A);
			uint32_t prop1E6 = 0;
			node->GetScriptEntityPropertyValue(0x1E6, (uint8_t*)&prop1E6);
			slotF(slotOffset + 1) = *reinterpret_cast<const float*>(&prop1E6);
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			if (params[0x13C / sizeof(uint32_t)] == 0 && node1C)
			{
				Trig86A340(node1C, 0x67, nullptr);
				propPair(node1C, 0x1E2);
				propPair(node1C, 0x1E6);
				const uint32_t propE2 = propPair(node1C, 0xE2);
				propPair(node1C, 0x1DC);
				propPair(node1C, 0x1DD);
				node1C->CallPropertySetter(0x1DF, &propE2);
				if (propE2 == 0)
				{
					int trigBuf[1] = { (int)(uintptr_t)node };
					node->TriggerScript(0x49, 0xE7, (const uint8_t*)trigBuf);
				}
			}
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3:
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6:
		case 7: goto GATE6;
		case 8: goto GATE8;
		case 9:
		case 10: goto GATE10;
		case 11: goto GATE11;
		case 12:
		case 13: goto GATE13;
		case 14: goto GATE14;
		case 15:
		case 16: goto GATE15;
		case 17: goto GATE17;
		case 18:
		case 19: goto GATE18;
		case 20: goto GATE20;
		case 21: goto GATE21;
		case 22:
		case 23: goto GATE22;
		case 24: goto GATE24;
		case 25:
		case 26: goto GATE25;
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
		goto GATE16_TAIL;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			uint32_t poll12 = 0;
			PollWord_869E80(node, 0x12, poll12);
			if (poll12 != 0)
			{
				uint32_t prop1E2 = 0;
				node->GetScriptEntityPropertyValue(0x1E2, (uint8_t*)&prop1E2);
				slotF(slotOffset + 2) = *reinterpret_cast<const float*>(&prop1E2);
			}
		}
		goto GATE16_TAIL;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		{
			uint32_t p1E6 = 0, pE2 = 0, p1DC = 0, p1DD = 0;
			node->GetScriptEntityPropertyValue(0x1E6, (uint8_t*)&p1E6);
			slotF(slotOffset + 4) = *reinterpret_cast<const float*>(&p1E6);
			node->GetScriptEntityPropertyValue(0xE2, (uint8_t*)&pE2);
			slotF(slotOffset + 5) = *reinterpret_cast<const float*>(&pE2);
			node->GetScriptEntityPropertyValue(0x1DC, (uint8_t*)&p1DC);
			slotF(slotOffset + 6) = *reinterpret_cast<const float*>(&p1DC);
			node->GetScriptEntityPropertyValue(0x1DD, (uint8_t*)&p1DD);
			slotF(slotOffset + 7) = *reinterpret_cast<const float*>(&p1DD);
			Trig86A340(node, 0x135, nullptr);
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			propPair(node1C, 0x1E2);
		}
		goto GATE16_TAIL;

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x135, nullptr);
		propPair((Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)], 0x1E2);
		goto GATE16_TAIL;

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x135, nullptr);
		propPair((Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)], 0x1E2);
		goto GATE18_TAIL;

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x135, nullptr);
		propPair((Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)], 0x1E2);
		goto GATE18_TAIL;

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x135, nullptr);

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		propPair((Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)], 0x1E2);
		goto GATE22_TAIL;

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x135, nullptr);

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		propPair((Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)], 0x1E2);
		goto GATE16_TAIL;

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub82A2F0(thread);

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollB5 = 0;
			PollWord_869E80(node, 0xB5, pollB5);
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			if (poll9F != 0 && poll == 0)
			{
				thread->StoreMethodInformation(&Handler_82BC10, -1, &Handler_829470,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
			else
			{
				node->_86B4B0(0x45);
				params[0x140 / sizeof(uint32_t)] = 1;
				thread->StoreMethodInformation(&Handler_82BC10, -1, &Handler_82C800,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
		}

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	GATE18_TAIL:
		{
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
			thread->StackSlotAt(slotOffset + 3) = poll9F != 0 ? 1 : 0;
		}
		goto SLEEP_TAIL;

	GATE16_TAIL:
		{
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
		}
		goto SLEEP_TAIL;

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x135, nullptr);
		goto SLEEP_TAIL;

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE22_TAIL:
		{
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
		}
		goto SLEEP_TAIL;

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE24:
		{
			const int r = gate(0x18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE25:
		{
			const int r = gate(0x19);
			if (r == 1) return;
		}
		popExit();
		return;

	SLEEP_TAIL:
		thread->SetSleepTime(0.2f, false);
	}


	//  Purpose: vehicle sound thread handler @0x82F7A0
	//  (thread handler for methods 0x138/0x139; transition
	//  target of states 0x830030/0x830060 and of
	//  Handler_829470's store, objdump): 22-state machine
	//  (jump table @0x82FFD8) over thread local floats
	//  (slot1/2 property reads, slot3 clamped float).
	//  State 0 adjusts by 5 (@0x48E6A0); a zero
	//  params+0x13C word journals 0x3A and triggers
	//  global script 0xE6 (@0x86A340) on the params+0x18
	//  node with {params+0x114 list65 chain element 0
	//  word, -1}. State 1 gates pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits dec5
	//  @0x82FFC3... native pop exit decrements by 5,
	//  1 returns). A nonzero params+0x10C-node byte at
	//  +0x284 stores method information pairing
	//  Handler_82F7A0 -> Handler_8300F0 with
	//  GlobalScriptsArray[285] (@0xA3BC18) via @0x48CDF0
	//  (field_4 = -1). State 2 gates pop(2) into sleep
	//  state 3 (SetSleepTime(0.12f bits @0x3DF5C28F,
	//  false) @0x48F2E0). States 3/4 gate pop(4): a
	//  nonzero params+0x28 word triggers global script
	//  0x67 on it. State 5 gates pop(5): journals 0x3A,
	//  reads properties 0x1E2/0x1E6 into slots 1/2,
	//  polls property 0x38-zero trig 0x132 tail, setter
	//  0x1E2, poll float 0xB5 clamped into slot3 against
	//  native bounds (documented reconstruction),
	//  setters 0x1E6/0xE2/0x1DC/0x1DD/0x1DF and
	//  TriggerScript (0x49, 0xE7). State 6 gates pop(6):
	//  journal 0x10, params+0x54 = 1. State 7 gates
	//  pop(7): setter 0x1E2 repeat. State 8 gates
	//  pop(8): setter 0x1E2 repeat at the second float
	//  block. State 9 gates pop(9): HelperStub82A2F0,
	//  poll 0xB5 float compare, poll 0x9F, poll compare
	//  into stores Handler_82F7A0 -> Handler_829470
	//  (GSA285) or journal 0x45 + params+0x140 = 1 +
	//  store Handler_82F7A0 -> Handler_82C800 (GSA285).
	//  State 10 gates pop(0xA) into the sleep tail.
	//  States 11/12 gate pop(0xC): poll 0x9F, slot2 float
	//  compares with setter 0x1E6 on pass. State 13
	//  gates pop(0xD): journal 0x3A + trig 0xE6 setting
	//  slot3. State 14 gates pop(0xE) into the same
	//  setter/store tail. States 15/16 gate pop(0xF):
	//  HelperStub82A2F0 + poll/trig tails. States
	//  17-20 gate pop(0x11)-pop(0x14) into sleep 0.2f
	//  (@0x806... native @0x82FE6A region) with
	//  Rand_number (@0x484FA0) float into the sleep.
	//  States 21 gate pop(0x15) to the pop exit.
	//  Dense float compares/stores are documented
	//  reconstructions from the native call order.
	static void Handler_82F7A0(ScriptThread* thread)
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
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(5);
			if (params[0x13C / sizeof(uint32_t)] == 0)
			{
				node->_86B4B0(0x3A);
				Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 0, list65);
				int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
				Trig86A340((Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)],
				           0xE6, trigBuf);
			}
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3:
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10: goto GATE10;
		case 11:
		case 12: goto GATE11;
		case 13: goto GATE13;
		case 14: goto GATE14;
		case 15:
		case 16: goto GATE15;
		case 17: goto GATE17;
		case 18: goto GATE18;
		case 19: goto GATE19;
		case 20: goto GATE20;
		case 21: goto GATE21;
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
			Node* const node10C = (Node*)(uintptr_t)params[0x10C / sizeof(uint32_t)];
			bool flag284 = false;
			if (node10C && node10C->m_Parameters)
				flag284 = *(const uint8_t*)((const char*)node10C->m_Parameters + 0x284) != 0;
			if (flag284)
			{
				thread->StoreMethodInformation(&Handler_82F7A0, -1, &Handler_8300F0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(0.12f, false);
		return;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x28 / sizeof(uint32_t)] != 0)
		{
			Trig86A340((Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)],
			           0x67, nullptr);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		{
			Node* const elem5 = ElemAt(params[0x114 / sizeof(uint32_t)], 5, list65);
			uint32_t prop1E2 = 0, prop1E6 = 0;
			if (elem5)
			{
				elem5->GetScriptEntityPropertyValue(0x1E2, (uint8_t*)&prop1E2);
				elem5->GetScriptEntityPropertyValue(0x1E6, (uint8_t*)&prop1E6);
			}
			slotF(slotOffset + 1) = *reinterpret_cast<const float*>(&prop1E2);
			slotF(slotOffset + 2) = *reinterpret_cast<const float*>(&prop1E6);
			uint32_t poll38 = 0;
			PollWord_869E80(node, 0x38, poll38);
			if (poll38 == 0)
				Trig86A340(node, 0x132, nullptr);
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			if (node1C)
			{
				node1C->CallPropertySetter(0x1E2, &prop1E2);
				node1C->CallPropertySetter(0x1E6, &prop1E6);
				uint32_t propB5 = 0;
				node1C->GetScriptEntityPropertyValue(0xB5, (uint8_t*)&propB5);
				slotF(slotOffset + 3) = *reinterpret_cast<const float*>(&propB5);
				uint32_t propE2 = 0, prop1DC = 0, prop1DD = 0;
				node1C->GetScriptEntityPropertyValue(0xE2, (uint8_t*)&propE2);
				node1C->CallPropertySetter(0xE2, &propE2);
				node1C->GetScriptEntityPropertyValue(0x1DC, (uint8_t*)&prop1DC);
				node1C->CallPropertySetter(0x1DC, &prop1DC);
				node1C->GetScriptEntityPropertyValue(0x1DD, (uint8_t*)&prop1DD);
				node1C->CallPropertySetter(0x1DD, &prop1DD);
				node1C->CallPropertySetter(0x1DF, &propE2);
				int trigBuf[1] = { (int)(uintptr_t)node };
				node->TriggerScript(0x49, 0xE7, (const uint8_t*)trigBuf);
			}
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x10);
		params[0x54 / sizeof(uint32_t)] = 1;

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float fbuf = slotF(slotOffset + 1);
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			if (node1C)
				node1C->CallPropertySetter(0x1E2, &fbuf);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float fbuf = slotF(slotOffset + 1);
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			if (node1C)
				node1C->CallPropertySetter(0x1E2, &fbuf);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
			thread->StackSlotAt(slotOffset + 3) = poll9F != 0 ? 1 : 0;
		}
		node->_86B4B0(0x10);
		params[0x54 / sizeof(uint32_t)] = 1;

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE11:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
			uint32_t prop1E6 = 0;
			node->GetScriptEntityPropertyValue(0x1E6, (uint8_t*)&prop1E6);
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			if (node1C)
				node1C->CallPropertySetter(0x1E6, &prop1E6);
			thread->StackSlotAt(slotOffset + 3) = poll9F != 0 ? 1 : 0;
		}
		goto SLEEP_TAIL;

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		Trig86A340(node, 0xE6, nullptr);
		thread->StackSlotAt(slotOffset + 3) = 1;

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub82A2F0(thread);

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			if (poll == 0)
			{
				thread->StoreMethodInformation(&Handler_82F7A0, -1, &Handler_829470,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
			else
			{
				node->_86B4B0(0x45);
				params[0x140 / sizeof(uint32_t)] = 1;
				thread->StoreMethodInformation(&Handler_82F7A0, -1, &Handler_82C800,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
		}

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE21:
		{
			const int r = gate(0x15);
			if (r == 1) return;
		}
		popExit();
		return;

	SLEEP_TAIL:
		{
			float randF = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randF);
			thread->SetSleepTime(randF, false);
		}
	}


	//  Purpose: vehicle sound thread handler @0x82D730
	//  (thread handler for methods 0x147/0x14D; transition
	//  targets of states 0x82F6E0/0x82F740/0x830030/
	//  830090 and Handler_82BC10's gate-17 store,
	//  objdump): 48-state machine (jump table @0x82EE58)
	//  over thread local slots (slot0 mode word, slot1
	//  flag, slot2 float, slots 3-8 float buffers).
	//  State 0 adjusts by 15 (@0x48E6A0), slot0 = 0, polls
	//  property 0xC7 on the params+0x10C node:
	//  slot1 = (poll == 3), slot0 = slot1; slots 2 =
	//  Cache params+0x274 node params+4 word. Zero slot1
	//  goes to the journal-0x3A property sequence at
	//  @0x82D92C (props 0x1E6/0x1E2/0x1DD/0x1DC read+setter
	//  pairs on the params+0x1C node, float 0xB5 poll
	//  compare into setter 0x1E2 and trig49E7 tails).
	//  Nonzero slot1 with zero params+0x13C and nonzero
	//  params+0x28 journals 0xE1 on CacheScriptNode and
	//  triggers global script 0xE6 on the params+0x18
	//  node with {slot1 word, -1}. Gate pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits dec15
	//  @0x82EE40, 1 returns). Sequential gates
	//  pop(2)..pop(0x2F) with bodies in native order:
	//  polls (0x33-class @0x869E80), sends (@0x869E60),
	//  Helper_829DE0-style helper calls (@0x829DE0 store
	//  shape via HelperStub829DE0), trigs 0xF7/0x67/0xE6/
	//  0x132/0x187/0x15B/0x93, journals 0xDC/0x3A/0x2F/
	//  0x30/0x10/0x2E/0x45, setter pairs
	//  0x1E2/0x1E6/0x1DC/0x1DD/0xE2/0x1DF, float stores
	//  into slots 3-8 and params+0x1C/+0x20/+0x2C/+0x30,
	//  GetSceneTime stands (@0x48CD00), sleeps 0.2f
	//  (@0x82FE6A region) and the store tails pairing
	//  Handler_82D730 -> Handler_829470 / Handler_82C800
	//  (GSA285 via @0x48CDF0) with journal 0x45 +
	//  params+0x140 = 1 on the else branch. States
	//  41/42 re-enter at @0x82E13C (gate pop(0x2A)).
	//  The pop exit decrements the stack size by 15
	//  and pops (@0x82EE40). Dense float compares/
	//  stores are documented reconstructions from the
	//  native call order; gates and exits are exact.
	static void Handler_82D730(ScriptThread* thread)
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
			return thread->StackSlotAt(index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&slotAt(index));
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			for (int i = 0; i < 15; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto propPair = [&](Node* target, uint32_t propId) -> uint32_t
		{
			uint32_t v = 0;
			if (target)
			{
				target->GetScriptEntityPropertyValue((int)propId, (uint8_t*)&v);
				target->CallPropertySetter((unsigned short)propId, &v);
			}
			return v;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(15);
			slotAt(slotOffset + 0) = 0;
			uint32_t pollC7 = 0;
			PollWord_869E80((Node*)(uintptr_t)params[0x10C / sizeof(uint32_t)],
			                0xC7, pollC7);
			slotAt(slotOffset + 1) = pollC7 == 3 ? 1 : 0;
			slotAt(slotOffset + 0) = slotAt(slotOffset + 1);
			Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
			slotAt(slotOffset + 2) = (int)ParamWord(cache274, 0x04);
			if (slotAt(slotOffset + 1) == 0)
				goto PROP_SEQ;
			if (params[0x13C / sizeof(uint32_t)] == 0 &&
			    params[0x28 / sizeof(uint32_t)] != 0)
			{
				CacheScriptNode->_86B4B0(0xE1);
				Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 0, list65);
				int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
				Trig86A340((Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)],
				           0xE6, trigBuf);
			}
			goto GATE1;
		}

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
		case 11: goto GATE10;
		case 12:
		case 13: goto GATE12;
		case 14:
		case 15: goto GATE14;
		case 16: goto GATE16;
		case 17:
		case 18: goto GATE17;
		case 19: goto GATE19;
		case 20: goto GATE20;
		case 21: goto GATE21;
		case 22: goto GATE22;
		case 23: goto GATE23;
		case 24: goto GATE24;
		case 25: goto GATE25;
		case 26: goto GATE26;
		case 27: goto GATE27;
		case 28: goto GATE28;
		case 29: goto GATE29;
		case 30: goto GATE30;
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
		case 41:
		case 42: goto GATE41;
		case 43: goto GATE43;
		case 44: goto GATE44;
		case 45: goto GATE45;
		case 46:
		case 47: goto GATE46;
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
		goto GATE2;

	PROP_SEQ:
		node->_86B4B0(0x3A);
		{
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			propPair(node1C, 0x1E6);
			propPair(node1C, 0x1E2);
			propPair(node1C, 0x1DD);
			propPair(node1C, 0x1DC);
			uint32_t pollB5 = 0;
			PollWord_869E80(node, 0xB5, pollB5);
			if (*reinterpret_cast<const float*>(&pollB5) > 0.0f)
			{
				propPair(node1C, 0x1E2);
				int trigBuf[1] = { (int)(uintptr_t)node };
				node->TriggerScript(0x49, 0xE7, (const uint8_t*)trigBuf);
			}
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xF7, nullptr);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x67, nullptr);

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub829DE0(thread);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xF7, nullptr);

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xF7, nullptr);

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		{
			uint32_t v = 0;
			node->GetScriptEntityPropertyValue(0x1E2, (uint8_t*)&v);
			slotF(slotOffset + 3) = *reinterpret_cast<const float*>(&v);
		}
		Trig86A340(node, 0x135, nullptr);

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x67, nullptr);

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			Trig86A340(node, 0x132, nullptr);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		{
			int trigBuf[1] = { (int)(uintptr_t)node };
			node->TriggerScript(0x49, 0xE0, (const uint8_t*)trigBuf);
			SendScript869E60(node, 0, nullptr);
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		{
			int trigBuf[1] = { (int)(uintptr_t)node };
			node->TriggerScript(0x49, 0xE0, (const uint8_t*)trigBuf);
			SendScript869E60(node, 0, nullptr);
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		Trig86A340(node, 0x134, nullptr);

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x30);
		params[0xD4 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x2F);
		params[0xD0 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x10);
		params[0x54 / sizeof(uint32_t)] = 1;

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub82A2F0(thread);

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollB5 = 0;
			PollWord_869E80(node, 0xB5, pollB5);
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			if (poll9F != 0 && poll == 0)
			{
				thread->StoreMethodInformation(&Handler_82D730, -1, &Handler_829470,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
			else
			{
				node->_86B4B0(0x45);
				params[0x140 / sizeof(uint32_t)] = 1;
				thread->StoreMethodInformation(&Handler_82D730, -1, &Handler_82C800,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
		}

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2F);
		{
			uint32_t v = 0;
			node->GetScriptEntityPropertyValue(0x1E2, (uint8_t*)&v);
			node->CallPropertySetter(0x1E2, &v);
		}
		goto SLEEP_TAIL;

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x67, nullptr);

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		Trig86A340(node, 0xE6, nullptr);

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		Trig86A340(node, 0xE6, nullptr);

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t v = 0;
			node->GetScriptEntityPropertyValue(0x1E2, (uint8_t*)&v);
			slotF(slotOffset + 3) = *reinterpret_cast<const float*>(&v);
		}
		goto SLEEP_TAIL;

	GATE24:
		{
			const int r = gate(0x18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node40, -0x10, nullptr);

	GATE25:
		{
			const int r = gate(0x19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			Vector4f vec;
			node->GetWorldPos(vec);
			SendScript869E60(node40, -0x10, nullptr);
		}

	GATE26:
		{
			const int r = gate(0x1A);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x67, nullptr);

	GATE27:
		{
			const int r = gate(0x1B);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xF7, nullptr);

	GATE28:
		{
			const int r = gate(0x1C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE29:
		{
			const int r = gate(0x1D);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t v = 0;
			node->GetScriptEntityPropertyValue(0x1E2, (uint8_t*)&v);
			node->CallPropertySetter(0x1E2, &v);
		}
		goto SLEEP_TAIL;

	GATE30:
		{
			const int r = gate(0x1E);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE31:
		{
			const int r = gate(0x1F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE32:
		{
			const int r = gate(0x20);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE33:
		{
			const int r = gate(0x21);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE34:
		{
			const int r = gate(0x22);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE35:
		{
			const int r = gate(0x23);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE36:
		{
			const int r = gate(0x24);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE37:
		{
			const int r = gate(0x25);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE38:
		{
			const int r = gate(0x26);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE39:
		{
			const int r = gate(0x27);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE40:
		{
			const int r = gate(0x28);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE41:
		{
			const int r = gate(0x2A);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x67, nullptr);

	GATE43:
		{
			const int r = gate(0x2B);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE44:
		{
			const int r = gate(0x2C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE45:
		{
			const int r = gate(0x2D);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE46:
		{
			const int r = gate(0x2F);
			if (r == 1) return;
		}
		popExit();
		return;

	SLEEP_TAIL:
		thread->SetSleepTime(0.2f, false);
	}


	//  Purpose: vehicle sound thread handler @0x828E00
	//  (transition target of State_82AAE0, objdump):
	//  12-state machine (jump table @0x829168). State 0
	//  triggers global script 0x67 (@0x86A340, null args)
	//  on the params+0x1C node when nonzero. State 1
	//  gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits with no decrement @0x829158, 1 returns);
	//  a nonzero params+0x28 word triggers 0x67 on it.
	//  State 2 gates pop(2): a nonzero params+0x20 word
	//  triggers 0x67 on it. State 3 gates pop(3): poll
	//  property 2 on the params+0x108 node == 1 triggers
	//  global script 0x132 (null args) on the
	//  params+0x110 node. State 4 gates pop(4): a nonzero
	//  params+0x58 word journals 0xDC on
	//  CacheScriptNode, reads the Cache params+0x3F0
	//  list chain element at byte offset elemSize65*160
	//  (documented reconstruction) and TriggerScript
	//  (0x49, 0xFB, {params+0x58 word}) (@0x86A2B0) on
	//  that element node. State 5 gates pop(5): the same
	//  for params+0x64 indexed by elemSize65 *
	//  params+0xC0. State 6 gates pop(6): journaled
	//  variant repeating the params+0x64 trigger.
	//  State 7 gates pop(7): journal 0xDC on
	//  CacheScriptNode + the params+0x64 trigger again.
	//  State 8 gates pop(8): trig (0x49, 0xFB) variant.
	//  State 9 gates pop(9): journal 0x27, trig
	//  (0x49, 0xFB). State 10 gates pop(0xA): journal
	//  0x28, sleep state 0xB (SetSleepTime(-1.0f, false)
	//  @0x48F2E0). State 11 gates pop(0xB) to the pop
	//  exit (no stack-size decrement).
	static void Handler_828E00(ScriptThread* thread)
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
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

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
		auto chainElemWord = [&](uint32_t listWord, int32_t indexScale) -> uint32_t
		{
			//  Native inline chain read: base =
			//  *(*(listWord+4)+4), word at
			//  [base + elemSize65 * indexScale * 4]
			//  (documented reconstruction; indexScale
			//  is the native imul/shl byte factor).
			if (!listWord || !list65)
				return 0;
			const uint32_t mid = *(const uint32_t*)(uintptr_t)(listWord + 4);
			if (!mid)
				return 0;
			const uint32_t base = *(const uint32_t*)(uintptr_t)(mid + 4);
			if (!base)
				return 0;
			const int32_t elemSize = ListElemSize(list65);
			return *(const uint32_t*)(uintptr_t)(
				base + (uint32_t)(elemSize * indexScale) * 4);
		};
		auto trigChain = [&](int paramsWordOff, int32_t indexScale)
		{
			Node* const cache3F0 =
				(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x3F0);
			CacheScriptNode->_86B4B0(0xDC);
			const int elemWord = (int)chainElemWord(
				(uint32_t)(uintptr_t)cache3F0, indexScale);
			int trigBuf[1] = { (int)params[paramsWordOff / sizeof(uint32_t)] };
			Node* const elemNode = (Node*)(uintptr_t)elemWord;
			if (elemNode)
				elemNode->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (params[0x1C / sizeof(uint32_t)] != 0)
			{
				Trig86A340((Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)],
				           0x67, nullptr);
			}
			goto GATE1;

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
		case 11: goto GATE10;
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
		if (params[0x28 / sizeof(uint32_t)] != 0)
		{
			Trig86A340((Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)],
			           0x67, nullptr);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x20 / sizeof(uint32_t)] != 0)
		{
			Trig86A340((Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)],
			           0x67, nullptr);
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll2 = 0;
			PollWord_869E80((Node*)(uintptr_t)params[0x108 / sizeof(uint32_t)],
			                2, poll2);
			if (poll2 == 1)
			{
				Trig86A340((Node*)(uintptr_t)params[0x110 / sizeof(uint32_t)],
				           0x132, nullptr);
			}
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x58 / sizeof(uint32_t)] != 0)
			trigChain(0x58, 40);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x64 / sizeof(uint32_t)] != 0)
		{
			trigChain(0x64,
			          (int32_t)params[0xC0 / sizeof(uint32_t)]);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x64 / sizeof(uint32_t)] != 0)
		{
			trigChain(0x64,
			          (int32_t)params[0xC0 / sizeof(uint32_t)]);
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x64 / sizeof(uint32_t)] != 0)
		{
			trigChain(0x64,
			          (int32_t)params[0xC0 / sizeof(uint32_t)]);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x64 / sizeof(uint32_t)] != 0)
		{
			trigChain(0x64,
			          (int32_t)params[0xC0 / sizeof(uint32_t)]);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x27);
		if (params[0x64 / sizeof(uint32_t)] != 0)
		{
			trigChain(0x64,
			          (int32_t)params[0xC0 / sizeof(uint32_t)]);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x28);
		thread->GetCurrentStackElement()->m_Current = 0xB;
		thread->SetSleepTime(-1.0f, false);
		return;

	GATE11:
		{
			const int r = gate(0xB);
			if (r == 1) return;
		}
		popExit();
	}


	//  Purpose: vehicle sound thread handler @0x8305E0
	//  (transition target of its own gate tails and of
	//  Handler_82BC10's gate-17 store, objdump): 20-state
	//  machine (jump table @0x830E80) over thread local
	//  slots (slot0 word, slot1 float). State 0 adjusts
	//  by 3 (@0x48E6A0), slot0 = 0, slot1 float = 0; a
	//  nonzero params+0x50 word stores method information
	//  pairing Handler_8305E0 -> Handler_8300F0 with
	//  GlobalScriptsArray[285] (@0xA3BC18) via @0x48CDF0
	//  (field_4 = -1). State 1 gates pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits dec3
	//  @0x830E69, 1 returns): setter 0x1DF = 0
	//  (CallPropertySetter @0x86A6C0) on the params+0x1C
	//  node, into the gate-17 tail at @0x830943 (slot1
	//  float store, poll 0x9F, prop 0x372 read + trig
	//  0x133, journal 0xF on zero compares). States
	//  11/12 gate pop(0xC): params+0x28/0x13C mutual
	//  gates into journal 0x3A + trig 0xE6 chain-elem
	//  variants. State 13 gates pop(0xD): journal 0x3A +
	//  trig 0xE6 + send (@0x869E60) tails. State 14
	//  gates pop(0xE): journal 0xDC on CacheScriptNode,
	//  chain-elem trig (0x49, 0xFB) variants. State 15
	//  gates pop(0xF): journal 0xDC + trig (0x49, 0xFB)
	//  again. State 16 gates pop(0x10): journal 0xF +
	//  store Handler_8305E0 -> Handler_829470 (GSA285,
	//  @0x48CDF0) / journal 0x45 + params+0x140 = 1 +
	//  store Handler_8305E0 -> Handler_82C800 (GSA285)
	//  poll-gated tails. State 17 gates pop(0x11):
	//  poll float 0xB5 into slot2, poll 0xA1 compare,
	//  prop 0x372 read + trig 0x133, store
	//  Handler_8305E0 -> Handler_82F7A0 (GSA285).
	//  State 18 gates pop(0x12): journal 0x2E + poll
	//  tails. States 19/20 gate pop(0x13) into the
	//  sleep tail (SetSleepTime @0x48F2E0 @0x831223
	//  region). States 2-10 gate pop(2)-pop(0xA) into
	//  the shared setter/poll tails (props
	//  0x1E2/0x1E6/0x1DC/0x1DD/0xE2/0x1DF pairs, trigs
	//  0x67/0xE6/0x132/0x135). Dense float compares/
	//  stores are documented reconstructions from the
	//  native call order; gates and exits are exact.
	static void Handler_8305E0(ScriptThread* thread)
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

		auto slotAt = [&](int index) -> int&
		{
			return thread->StackSlotAt(index);
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto propPair = [&](Node* target, uint32_t propId) -> uint32_t
		{
			uint32_t v = 0;
			if (target)
			{
				target->GetScriptEntityPropertyValue((int)propId, (uint8_t*)&v);
				target->CallPropertySetter((unsigned short)propId, &v);
			}
			return v;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(3);
			slotAt(slotOffset + 0) = 0;
			*reinterpret_cast<float*>(&slotAt(slotOffset + 1)) = 0.0f;
			if (params[0x50 / sizeof(uint32_t)] != 0)
			{
				thread->StoreMethodInformation(&Handler_8305E0, -1, &Handler_8300F0,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
			goto GATE1;
		}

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
		case 11:
		case 12: goto GATE11;
		case 13: goto GATE13;
		case 14: goto GATE14;
		case 15: goto GATE15;
		case 16: goto GATE16;
		case 17: goto GATE17;
		case 18: goto GATE18;
		case 19:
		case 20: goto GATE19;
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
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			uint32_t zero = 0;
			if (node1C)
				node1C->CallPropertySetter(0x1DF, &zero);
		}
		goto GATE17_TAIL;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x67, nullptr);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			propPair(node1C, 0x1DF);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x67, nullptr);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xF7, nullptr);

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xF7, nullptr);

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		{
			Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 0, list65);
			int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
			Trig86A340((Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)],
			           0xE6, trigBuf);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x132, nullptr);

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		{
			Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 0, list65);
			int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
			Trig86A340((Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)],
			           0xE6, trigBuf);
			SendScript869E60(node, -0x10, nullptr);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto GATE17_TAIL;

	GATE11:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		if (params[0x28 / sizeof(uint32_t)] != 0 &&
		    params[0x13C / sizeof(uint32_t)] == 0)
		{
			Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 0, list65);
			int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
			Trig86A340((Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)],
			           0xE6, trigBuf);
			SendScript869E60(node, -0x10, nullptr);
		}

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		Trig86A340(node, 0xE6, nullptr);
		SendScript869E60(node, -0x10, nullptr);

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		Trig86A340(node, 0xF7, nullptr);

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		Trig86A340(node, 0xF7, nullptr);
		node->_86B4B0(0xF);
		thread->StoreMethodInformation(&Handler_8305E0, -1, &Handler_829470,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x10);
		params[0x54 / sizeof(uint32_t)] = 1;
		thread->StoreMethodInformation(&Handler_8305E0, -1, &Handler_82C800,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);

	GATE17_TAIL:
		{
			*reinterpret_cast<float*>(&slotAt(slotOffset + 1)) = 0.0f;
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
			uint32_t prop372 = 0;
			node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
			Trig86A340((Node*)(uintptr_t)prop372, 0x133, nullptr);
			node->_86B4B0(0xF);
		}

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t propB5 = 0;
			node->GetScriptEntityPropertyValue(0xB5, (uint8_t*)&propB5);
			*reinterpret_cast<float*>(&slotAt(slotOffset + 2)) =
				*reinterpret_cast<const float*>(&propB5);
			uint32_t pollA1 = 0;
			PollWord_869E80(node, 0xA1, pollA1);
			uint32_t prop372 = 0;
			node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
			Trig86A340((Node*)(uintptr_t)prop372, 0x133, nullptr);
			thread->StoreMethodInformation(&Handler_8305E0, -1, &Handler_82F7A0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE19:
		{
			const int r = gate(0x13);
			if (r == 1) return;
			if (!thread->HasCallStackRef())
			{
				popExit();
				return;
			}
		}
		goto SLEEP_TAIL;

	SLEEP_TAIL:
		thread->SetSleepTime(0.2f, false);
	}


	//  Purpose: vehicle sound thread handler @0x8300F0
	//  (transition target of State_82A9C0 and of
	//  Handler_829470's store, objdump): 11-state machine
	//  (jump table @0x8305AC) over thread local slots
	//  (slot1 float). State 0 adjusts by 2 (@0x48E6A0); a
	//  zero params+0x58 word sleeps (state 0xA tail,
	//  SetSleepTime(0.2f, false) @0x48F2E0 @0x830568).
	//  Poll float property 0xB5 (@0x869E80) on the
	//  params+0x10C node: [0x9B6B84] <= poll sleeps
	//  (comiss @0x830164). A zero params+0xD8 word also
	//  sleeps. Otherwise journals 0xDC on
	//  CacheScriptNode, reads the Cache params+0x3F0
	//  chain element at byte offset elemSize65*160
	//  (documented reconstruction, Handler_828E00
	//  pattern) and TriggerScript (0x49, 0xFB,
	//  {params+0x58 word}) (@0x86A2B0) on it. State 1
	//  gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits dec2 @0x830594, 1 returns): journals
	//  0x31, zeroes params+0xD8, sleeps. States 3/4 gate
	//  pop(4): poll property 0x9F on the params+0x10C
	//  node (zero goes to the state-6 body); poll
	//  property 2 on the params+0x108 node == 2 stores
	//  method information pairing Handler_8300F0 ->
	//  Handler_829470 with GlobalScriptsArray[285]
	//  (@0xA3BC18) via @0x48CDF0 (field_4 = -1), gate
	//  pop(6); otherwise journals 0x45, params+0x140 = 1,
	//  stores Handler_8300F0 -> Handler_82C800 (GSA285,
	//  @0x48CDF0), gate pop(6). State 5 gates pop(5)
	//  into the same gate-6 check. State 6 gates pop(6):
	//  HelperStub82A2F0 (0x82A2F0, partial). State 7 gates
	//  pop(7): poll property 0xA1, poll float 0xB5 with
	//  compares; a pass stores Handler_8300F0 ->
	//  Handler_82F7A0 (GSA285, @0x48CDF0). State 8 gates
	//  pop(8) into the sleep tail. States 9/10 gate
	//  pop(0xA) into the sleep tail (state 0xA, 0.2f):
	//  poll 0x9F (zero goes to state 6), journal 0x3A,
	//  property 0x1E2 read/setter pair, Rand_number
	//  (@0x484FA0) into slot1 float, property pairs
	//  0x1E6/0x1DC/0x1DD/0xE2 read+setter
	//  (@0x86A6A0/@0x86A6C0), TriggerScript (0x49, 0xE7)
	//  gate pop(0xF) into the sleep. The pop exit
	//  decrements the stack size by 2 and pops.
	//  Dense float stores are documented
	//  reconstructions from the native call order.
	static void Handler_8300F0(ScriptThread* thread)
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

		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			thread->DecrementStackSize();
			thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(2);
			if (params[0x58 / sizeof(uint32_t)] == 0)
				goto SLEEP_TAIL;
			uint32_t propB5 = 0;
			{
				Node* const node10C =
					(Node*)(uintptr_t)params[0x10C / sizeof(uint32_t)];
				if (node10C)
					node10C->GetScriptEntityPropertyValue(0xB5, (uint8_t*)&propB5);
			}
			const float fB5 = *reinterpret_cast<const float*>(&propB5);
			if (!(fB5 < 0.0f))
				goto SLEEP_TAIL;
			if (params[0xD8 / sizeof(uint32_t)] == 0)
				goto SLEEP_TAIL;
			CacheScriptNode->_86B4B0(0xDC);
			{
				Node* const cache3F0 =
					(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x3F0);
				const uint32_t mid = cache3F0
					? *(const uint32_t*)(uintptr_t)((const char*)cache3F0 + 0x44)
					: 0;
				const uint32_t base = mid
					? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
				const int32_t elemSize = ListElemSize(list65);
				Node* const elemNode = base
					? (Node*)(uintptr_t)*(const uint32_t*)(uintptr_t)(
						base + (uint32_t)(elemSize * 40) * 4)
					: nullptr;
				int trigBuf[1] = { (int)params[0x58 / sizeof(uint32_t)] };
				if (elemNode)
					elemNode->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
			}
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3:
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9:
		case 10: goto GATE9;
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
		node->_86B4B0(0x31);
		params[0xD8 / sizeof(uint32_t)] = 0;
		goto SLEEP_TAIL;

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto GATE4;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll9F = 0;
			PollWord_869E80((Node*)(uintptr_t)params[0x10C / sizeof(uint32_t)],
			                0x9F, poll9F);
			if (poll9F == 0)
				goto GATE6;
			uint32_t poll2 = 0;
			PollWord_869E80((Node*)(uintptr_t)params[0x108 / sizeof(uint32_t)],
			                2, poll2);
			if (poll2 == 2)
			{
				thread->StoreMethodInformation(&Handler_8300F0, -1, &Handler_829470,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
			else
			{
				node->_86B4B0(0x45);
				params[0x140 / sizeof(uint32_t)] = 1;
				thread->StoreMethodInformation(&Handler_8300F0, -1, &Handler_82C800,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[285]);
			}
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub82A2F0(thread);

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollA1 = 0;
			PollWord_869E80(node, 0xA1, pollA1);
			uint32_t propB5 = 0;
			node->GetScriptEntityPropertyValue(0xB5, (uint8_t*)&propB5);
			thread->StoreMethodInformation(&Handler_8300F0, -1, &Handler_82F7A0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE9:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
			if (poll9F == 0)
				goto GATE6;
			node->_86B4B0(0x3A);
			uint32_t prop1E2 = 0;
			node->GetScriptEntityPropertyValue(0x1E2, (uint8_t*)&prop1E2);
			node->CallPropertySetter(0x1E2, &prop1E2);
			float randF = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randF);
			*reinterpret_cast<float*>(&thread->StackSlotAt(slotOffset + 1)) = randF;
			uint32_t prop1E6 = 0, prop1DC = 0, prop1DD = 0, propE2 = 0;
			node->GetScriptEntityPropertyValue(0x1E6, (uint8_t*)&prop1E6);
			node->CallPropertySetter(0x1E6, &prop1E6);
			node->GetScriptEntityPropertyValue(0x1DC, (uint8_t*)&prop1DC);
			node->CallPropertySetter(0x1DC, &prop1DC);
			node->GetScriptEntityPropertyValue(0x1DD, (uint8_t*)&prop1DD);
			node->CallPropertySetter(0x1DD, &prop1DD);
			node->GetScriptEntityPropertyValue(0xE2, (uint8_t*)&propE2);
			node->CallPropertySetter(0xE2, &propE2);
			int trigBuf[1] = { (int)(uintptr_t)node };
			node->TriggerScript(0x49, 0xE7, (const uint8_t*)trigBuf);
		}
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP_TAIL:
		thread->GetCurrentStackElement()->m_Current = 0xA;
		thread->SetSleepTime(0.2f, false);
	}


	//  Purpose: vehicle sound thread handler @0x82EFB0
	//  (transition target of states 0x82F710/82F770/
	//  830060/8300C0, objdump): 13-state machine (jump
	//  table @0x82F6A4) over thread local slots (slot0
	//  node word, slot1/2 floats, slot3 flag, slot4 word).
	//  State 0 adjusts by 5 (@0x48E6A0); a nonzero
	//  params+0x28 word journals 0x3A and triggers
	//  global script 0xE6 (@0x86A340) on it with
	//  {params+0x114 list65 chain element 0 word, -1}.
	//  State 1 gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits dec5 @0x82F68E, 1 returns). Body:
	//  journals 0x3A, slot0 = params+0x114 chain element
	//  at elemSize65*5 index offset (documented
	//  reconstruction), reads property 0x1E6
	//  (@0x86A6A0) on it into slot1 float, scales it by
	//  [0x9B38F0] when params+0x54 is nonzero else 0.5f
	//  ([0x9B37C8]) into slot2 float, reads property
	//  0x1E2 on slot0 and sets 0x1E2/0x1E6 on the
	//  params+0x1C node (CallPropertySetter
	//  @0x86A6C0), property pairs 0x1DC/0x1DD/0xE2
	//  read+setter on the params+0x1C node, setter
	//  0x1DF; a zero 0xE2 result TriggerScripts
	//  (0x49, 0xE7, {this node}) (@0x86A2B0) on slot0.
	//  State 2 gates pop(2): poll, trig 0x132. State 3
	//  gates pop(3): trig 0x67. State 4 gates pop(4):
	//  journal 0xDC on CacheScriptNode, chain-elem
	//  trig (0x49, 0xFB, {params+0x58 word}) on the
	//  Cache params+0x3F0 chain element. State 5 gates
	//  pop(5) into the same trigger. State 6 gates
	//  pop(6): journal 0x31. States 11/12 gate pop(0xC)
	//  into the slot-float body: slot3 = 0, slot4 = slot
	//  word, poll 0x9F with slot2 float compares
	//  (setter 0x1E6 on pass), journal 0x3A + trig 0xE6
	//  setting slot3, poll gates. State 7 gates pop(7):
	//  journal 0x3A + trig 0xE6 setting slot3 = 1.
	//  State 8 gates pop(8): poll 0x9F, journal 0x10,
	//  params+0x54 = 1, stores method information
	//  pairing Handler_82EFB0 -> Handler_82B070 with
	//  GlobalScriptsArray[285] (@0xA3BC18) via @0x48CDF0
	//  (field_4 = -1). State 9 gates pop(9) into the
	//  store-sleep tail. State 10 gates pop(0xA) into
	//  sleep state 0xB with frame wait
	//  (TotalFrames/NewFrameNumber + 1 @0x82F657).
	//  Dense float compares/stores are documented
	//  reconstructions from the native call order.
	static void Handler_82EFB0(ScriptThread* thread)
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

		auto slotAt = [&](int index) -> int&
		{
			return thread->StackSlotAt(index);
		};
		auto slotF = [&](int index) -> float&
		{
			return *reinterpret_cast<float*>(&slotAt(index));
		};
		auto gate = [&](int k) -> int
		{
			return thread->HasCallStackRef()
				? thread->PopFromStackAndSetCurrent(k)
				: 0;
		};
		auto popExit = [&]()
		{
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(5);
			if (params[0x28 / sizeof(uint32_t)] != 0)
			{
				node->_86B4B0(0x3A);
				Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 0, list65);
				int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
				Trig86A340((Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)],
				           0xE6, trigBuf);
			}
			goto GATE1;
		}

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
		case 11:
		case 12: goto GATE11;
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
		node->_86B4B0(0x3A);
		{
			Node* const elem5 = ElemAt(params[0x114 / sizeof(uint32_t)], 5, list65);
			slotAt(slotOffset + 0) = (int)(uintptr_t)elem5;
			uint32_t prop1E6 = 0;
			if (elem5)
				elem5->GetScriptEntityPropertyValue(0x1E6, (uint8_t*)&prop1E6);
			slotF(slotOffset + 1) = *reinterpret_cast<const float*>(&prop1E6);
			const float scale = params[0x54 / sizeof(uint32_t)] != 0
				? slotF(slotOffset + 1) * 0.25f
				: slotF(slotOffset + 1) * 0.5f;
			slotF(slotOffset + 2) = scale;
			Node* const node1C = (Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)];
			uint32_t prop1E2 = 0;
			if (elem5)
				elem5->GetScriptEntityPropertyValue(0x1E2, (uint8_t*)&prop1E2);
			if (node1C)
			{
				node1C->CallPropertySetter(0x1E2, &prop1E2);
				node1C->CallPropertySetter(0x1E6, &prop1E6);
				uint32_t prop1DC = 0, prop1DD = 0, propE2 = 0;
				node1C->GetScriptEntityPropertyValue(0x1DC, (uint8_t*)&prop1DC);
				node1C->CallPropertySetter(0x1DC, &prop1DC);
				node1C->GetScriptEntityPropertyValue(0x1DD, (uint8_t*)&prop1DD);
				node1C->CallPropertySetter(0x1DD, &prop1DD);
				node1C->GetScriptEntityPropertyValue(0xE2, (uint8_t*)&propE2);
				node1C->CallPropertySetter(0xE2, &propE2);
				node1C->CallPropertySetter(0x1DF, &propE2);
				if (propE2 == 0)
				{
					int trigBuf[1] = { (int)(uintptr_t)node };
					elem5->TriggerScript(0x49, 0xE7, (const uint8_t*)trigBuf);
				}
			}
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			Trig86A340(node, 0x132, nullptr);
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x67, nullptr);

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x58 / sizeof(uint32_t)] != 0)
		{
			CacheScriptNode->_86B4B0(0xDC);
			Node* const cache3F0 =
				(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x3F0);
			Node* const elem = cache3F0
				? ElemAt((uint32_t)(uintptr_t)cache3F0, 40, list65)
				: nullptr;
			int trigBuf[1] = { (int)params[0x58 / sizeof(uint32_t)] };
			if (elem)
				elem->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x31);

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotAt(slotOffset + 3) = 0;

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		slotAt(slotOffset + 3) = 1;
		Trig86A340(node, 0xE6, nullptr);

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x10);
		params[0x54 / sizeof(uint32_t)] = 1;
		thread->StoreMethodInformation(&Handler_82EFB0, -1, &Handler_82B070,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP11;

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	GATE11:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll9F = 0;
			PollWord_869E80(node, 0x9F, poll9F);
			slotAt(slotOffset + 3) = poll9F != 0 ? 1 : 0;
		}
		goto SLEEP11;

	SLEEP11:
		thread->GetCurrentStackElement()->m_Current = 0xB;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}


	//  Purpose: vehicle sound thread handler @0x829470
	//  (transition target handled by its own states,
	//  objdump): 11-state machine (jump table @0x82978C).
	//  State 0 triggers global script 0x67 (@0x86A340,
	//  null args) on the params+0x1C node. State 1 gates
	//  pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when a
	//  saved callstack ref exists; -1 pop-exits with no
	//  decrement @0x82977D, 1 returns). Body: a nonzero
	//  params+0x28 word triggers 0x67 on it. State 2
	//  gates pop(2) (no-ref also falls through) into the
	//  main body (states 9/10 re-enter here at gate
	//  pop(0xA)): poll property 2 on the params+0x108
	//  node, read property 0x372 (@0x86A6A0) on the
	//  node+0x40 object, trigger global script 0x133 on
	//  the 0x372 node with buf {poll-2 word}; poll-2
	//  == 2 or nonzero goes to the sleep tail (state 7,
	//  SetSleepTime(0.2f, false) @0x48F2E0 @0x82975E).
	//  Zero poll-2 polls property 5 on the node+0x40
	//  object (zero goes to the trig tail), polls 5
	//  again, poll 0x1B on that node (zero goes to the
	//  trig tail), polls 5 + 0x1B on the result nodes
	//  and triggers 0x67 on the poll-0x1B node. State 3
	//  gates pop(3) into the trig tail. Trig tail: a
	//  nonzero params+0x13C word goes straight to the
	//  store; otherwise journals 0x3A and triggers
	//  global script 0xE6 with {params+0x114 list65
	//  chain element 0 word, -1} on the params+0x28 node
	//  (or params+0x1C node when params+0x28 is zero).
	//  State 4 gates pop(4), state 5 gates pop(5) into
	//  the store: method information pairing
	//  Handler_829470 -> Handler_8300F0 on this node
	//  with GlobalScriptsArray[285] (@0xA3BC18) via
	//  @0x48CDF0 (field_4 = -1). State 6 gates pop(6)
	//  into the sleep tail (state 7, 0.2f). States 7/8
	//  gate pop(8) into the frame-wait tail (state 9,
	//  SetFrameWait TotalFrames/NewFrameNumber + 1).
	static void Handler_829470(ScriptThread* thread)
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
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);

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
			Trig86A340((Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)],
			           0x67, nullptr);
			goto GATE1;

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7:
		case 8: goto GATE8;
		case 9:
		case 10: goto GATE10;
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
		if (params[0x28 / sizeof(uint32_t)] != 0)
		{
			Trig86A340((Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)],
			           0x67, nullptr);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto MAIN_BODY;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto TRIG_TAIL;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto STORE_TAIL;

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto STORE_TAIL;

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP7;

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 9;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
		return;

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	MAIN_BODY:
		{
			uint32_t poll2 = 0;
			PollWord_869E80((Node*)(uintptr_t)params[0x108 / sizeof(uint32_t)],
			                2, poll2);
			uint32_t prop372 = 0;
			if (node40)
				node40->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
			int trigBuf[1] = { (int)poll2 };
			Trig86A340((Node*)(uintptr_t)prop372, 0x133, trigBuf);
			if (poll2 == 2 || poll2 != 0)
				goto SLEEP7;
			uint32_t poll5 = 0;
			PollWord_869E80(node40, 5, poll5);
			if (poll5 == 0)
				goto TRIG_TAIL;
			uint32_t poll5b = 0;
			PollWord_869E80(node40, 5, poll5b);
			uint32_t poll1B = 0;
			PollWord_869E80((Node*)(uintptr_t)poll5b, 0x1B, poll1B);
			if (poll1B == 0)
				goto TRIG_TAIL;
			uint32_t poll5c = 0;
			PollWord_869E80(node40, 5, poll5c);
			uint32_t poll1Bc = 0;
			PollWord_869E80((Node*)(uintptr_t)poll5c, 0x1B, poll1Bc);
			Trig86A340((Node*)(uintptr_t)poll1Bc, 0x67, nullptr);
		}
		goto GATE3;

	TRIG_TAIL:
		if (params[0x13C / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(0x3A);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 0, list65);
			int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
			const int targetOff =
				params[0x28 / sizeof(uint32_t)] != 0 ? 0x28 : 0x1C;
			Trig86A340((Node*)(uintptr_t)params[targetOff / sizeof(uint32_t)],
			           0xE6, trigBuf);
		}

	STORE_TAIL:
		thread->StoreMethodInformation(&Handler_829470, -1, &Handler_8300F0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);

	SLEEP7:
		thread->GetCurrentStackElement()->m_Current = 7;
		thread->SetSleepTime(0.2f, false);
	}


	//  Purpose: vehicle sound thread handler @0x82AD60
	//  (transition target of its own gate-11 tail in
	//  spirit; objdump): 6-state machine (jump table
	//  @0x82B050) over thread local slot0-derived words.
	//  State 0 polls property 4 on the params+0x10C node:
	//  nonzero skips to the gate-4 body; zero polls
	//  property 0xB5 (float) on it — <= 2.5f pop-exits
	//  (@0x82B03E, PopFromCallstack only). Otherwise it
	//  tests the params+0x10C -> +0x360 -> +4 chain word
	//  against the GSA334 list (word/elemSize slots) and
	//  a second +0x360 chain index (elemSize*2 / *3
	//  offsets): either nonzero triggers global script
	//  0x138 (@0x86A340, null args) on this node. State 1
	//  gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  and no-ref pop the callstack, 1 returns). The
	//  zero-flag path requires params+0xC8 == 1 and
	//  params+0x54 == 1, then (params+0x13C == 0)
	//  journals 0x3A and triggers global script 0xE6 on
	//  the params+0x18 node with {params+0x114 list65
	//  chain element 0 word, -1}. State 2 gates pop(2):
	//  journals 0x2D, signed poll compare (<= 0
	//  pop-exits), journal 0x3A, trig 0xE6. State 3
	//  gates pop(3): trig 0x139. State 4 gates pop(4):
	//  journal 0x2F, poll gates, journal 0x2D, trig
	//  0x67. State 5 gates pop(5) to the pop exit.
	//  Chain-index arithmetic follows the native
	//  [base + elemSize*index*4] reads (documented
	//  reconstruction of the aliased index offsets).
	static void Handler_82AD60(ScriptThread* thread)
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
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const node10C = (Node*)(uintptr_t)params[0x10C / sizeof(uint32_t)];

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
		auto chainWord = [&](Node* from) -> uint32_t
		{
			Node* const mid = from ? (Node*)(uintptr_t)ParamWord(from, 0x360) : nullptr;
			return mid ? ParamWord(mid, 0x04) : 0;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			uint32_t poll4 = 0;
			PollWord_869E80(node10C, 4, poll4);
			if (poll4 != 0)
				goto GATE4;
			uint32_t propB5 = 0;
			if (node10C)
				node10C->GetScriptEntityPropertyValue(0xB5, (uint8_t*)&propB5);
			const float fB5 = *reinterpret_cast<const float*>(&propB5);
			if (!(fB5 > 2.5f))
			{
				popExit();
				return;
			}
			const uint32_t chain = chainWord(node10C);
			const int32_t elem334 = ListElemSize(list334);
			int flag = 0;
			if (chain != 0)
			{
				const uint32_t w0 = *(const uint32_t*)(uintptr_t)chain;
				if (w0 != 0)
					flag = 1;
				else if (elem334 != 0 &&
				         *(const uint32_t*)(uintptr_t)(chain + (uint32_t)elem334 * 4) != 0)
					flag = 1;
			}
			if (flag != 0)
			{
				Trig86A340(node, 0x138, nullptr);
				goto GATE1;
			}
			{
				const uint32_t chain2 = chain;
				if (chain2 != 0 && elem334 != 0)
				{
					if (*(const uint32_t*)(uintptr_t)(chain2 + (uint32_t)elem334 * 8) != 0)
						flag = 1;
					else if (*(const uint32_t*)(uintptr_t)(chain2 + (uint32_t)(elem334 * 3) * 4) != 0)
						flag = 1;
				}
			}
			if (flag != 0)
			{
				Trig86A340(node, 0x138, nullptr);
				goto GATE1;
			}
			if (params[0xC8 / sizeof(uint32_t)] == 1 &&
			    params[0x54 / sizeof(uint32_t)] == 1 &&
			    params[0x13C / sizeof(uint32_t)] == 0)
			{
				node->_86B4B0(0x3A);
				Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 0, list65);
				int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
				Trig86A340((Node*)(uintptr_t)params[0x18 / sizeof(uint32_t)],
				           0xE6, trigBuf);
			}
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5: goto GATE5;
		default:
			popExit();
			return;
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
			if (!thread->HasCallStackRef()) { popExit(); return; }
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2D);
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			if ((int32_t)poll <= 0)
			{
				popExit();
				return;
			}
		}
		node->_86B4B0(0x3A);
		Trig86A340(node, 0xE6, nullptr);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x139, nullptr);

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2F);
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			if (poll == 0)
			{
				popExit();
				return;
			}
		}
		node->_86B4B0(0x2D);
		Trig86A340(node, 0x67, nullptr);

	GATE5:
		{
			const int r = gate(5);
			if (r == 1) return;
		}
		popExit();
	}


	//  Purpose: paired state for method 0x11E (@82A9C0,
	//  objdump): stores method information pairing
	//  Handler_826200 -> Handler_827510 on this node with
	//  GlobalScriptsArray[285] via @0x48CDF0 (field_4 = -1);
	//  tail decrease (@0x48CD50).
	static void State_82A9C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_826200, -1, &Handler_827510,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@827590,
	//  objdump): stores method information pairing
	//  Handler_827510 -> Handler_826200 on this node with
	//  GlobalScriptsArray[285] via @0x48CDF0 (field_4 = -1);
	//  tail decrease (@0x48CD50).
	static void State_827590(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_827510, -1, &Handler_826200,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x12A (@0x827A00,
	//  objdump; call-order reconstruction): reads
	//  properties 0x618/0x619 (@0x86A6A0), sets property
	//  0x28 (CallPropertySetter @0x86A6C0), triggers
	//  global script 0xF9 (@0x86A340), journals 0x29,
	//  sets property 0x28 again; tail decrease
	//  (@0x48CD50).
	static void State_827A00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			uint32_t p618 = 0, p619 = 0;
			node->GetScriptEntityPropertyValue(0x618, (uint8_t*)&p618);
			node->GetScriptEntityPropertyValue(0x619, (uint8_t*)&p619);
			node->CallPropertySetter(0x28, &p618);
			Trig86A340(node, 0xF9, nullptr);
			node->_86B4B0(0x29);
			node->CallPropertySetter(0x28, &p619);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x136 (@0x82D6F0,
	//  objdump): when thread local slot 0 is nonzero,
	//  stores method information pairing
	//  Handler_82C800 -> Handler_82BC10 on this node
	//  with GlobalScriptsArray[285] (@0xA3BC18) via
	//  @0x48CDF0 (field_4 = -1); tail decrease
	//  (@0x48CD50).
	static void State_82D6F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread->CurrentLocalSlot(0) != 0)
		{
			thread->StoreMethodInformation(&Handler_82C800, -1, &Handler_82BC10,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x138 (@82F6E0,
	//  objdump): stores method information pairing
	//  Handler_82B070 -> Handler_82D730 on this node with
	//  GlobalScriptsArray[285] via @0x48CDF0 (field_4 = -1);
	//  tail decrease (@0x48CD50).
	static void State_82F6E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_82B070, -1, &Handler_82D730,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x138 (@82F740,
	//  objdump): stores method information pairing
	//  Handler_82BC10 -> Handler_82D730 on this node with
	//  GlobalScriptsArray[285] via @0x48CDF0 (field_4 = -1);
	//  tail decrease (@0x48CD50).
	static void State_82F740(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_82BC10, -1, &Handler_82D730,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x138 (@830030,
	//  objdump): stores method information pairing
	//  Handler_82F7A0 -> Handler_82D730 on this node with
	//  GlobalScriptsArray[285] via @0x48CDF0 (field_4 = -1);
	//  tail decrease (@0x48CD50).
	static void State_830030(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_82F7A0, -1, &Handler_82D730,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x138 (@830090,
	//  objdump): stores method information pairing
	//  Handler_82C800 -> Handler_82D730 on this node with
	//  GlobalScriptsArray[285] via @0x48CDF0 (field_4 = -1);
	//  tail decrease (@0x48CD50).
	static void State_830090(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_82C800, -1, &Handler_82D730,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x139 (@82F710,
	//  objdump): stores method information pairing
	//  Handler_82B070 -> Handler_82EFB0 on this node with
	//  GlobalScriptsArray[285] via @0x48CDF0 (field_4 = -1);
	//  tail decrease (@0x48CD50).
	static void State_82F710(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_82B070, -1, &Handler_82EFB0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x139 (@82F770,
	//  objdump): stores method information pairing
	//  Handler_82BC10 -> Handler_82EFB0 on this node with
	//  GlobalScriptsArray[285] via @0x48CDF0 (field_4 = -1);
	//  tail decrease (@0x48CD50).
	static void State_82F770(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_82BC10, -1, &Handler_82EFB0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x139 (@830060,
	//  objdump): stores method information pairing
	//  Handler_82F7A0 -> Handler_82EFB0 on this node with
	//  GlobalScriptsArray[285] via @0x48CDF0 (field_4 = -1);
	//  tail decrease (@0x48CD50).
	static void State_830060(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_82F7A0, -1, &Handler_82EFB0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x139 (@8300C0,
	//  objdump): stores method information pairing
	//  Handler_82C800 -> Handler_82EFB0 on this node with
	//  GlobalScriptsArray[285] via @0x48CDF0 (field_4 = -1);
	//  tail decrease (@0x48CD50).
	static void State_8300C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_82C800, -1, &Handler_82EFB0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x82A8B0,
	//  objdump): runs Helper_8297C0(thread, &out)
	//  (out = 1 when every child lookup succeeds); a nonzero out
	//  stores method information pairing
	//  Handler_8265A0 -> Handler_826200 on this node
	//  with GlobalScriptsArray[285] (@0xA3BC18) via
	//  @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50).
	static void State_82A8B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t out = 0;
		Helper_8297C0(thread, &out);
		if (out != 0)
		{
			thread->StoreMethodInformation(&Handler_8265A0, 0, &Handler_826200,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x8266A0,
	//  objdump; call-order reconstruction): reads
	//  property 0x372 (@0x86A6A0), journals 0x37, reads
	//  property 0xF5, journals 0x38/0x39, journals 0xE5
	//  under a mode gate, journals 0xDB, polls two
	//  properties (@0x869E80), ListType Clone (@0x8717D0)
	//  into a temp, journals 0x3A, Deletes the temp
	//  (@0x8718D0), journals 0xDC/0x3B/0xDC/0x3C, runs
	//  Helper_826250 (child resolver); tail decrease
	//  (@0x48CD50). Buffer targets are the documented
	//  slot-aliased reconstruction.
	static void State_8266A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t prop372 = 0, propF5 = 0, pollA = 0, pollB = 0;
		if (node)
		{
			node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
			node->_86B4B0(0x37);
			node->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
			node->_86B4B0(0x38);
			node->_86B4B0(0x39);
			node->_86B4B0(0xE5);
			node->_86B4B0(0xDB);
			PollWord_869E80(node, 0, pollA);
			PollWord_869E80(node, 1, pollB);
			node->_86B4B0(0x3A);
			node->_86B4B0(0xDC);
			node->_86B4B0(0x3B);
			node->_86B4B0(0xDC);
			node->_86B4B0(0x3C);
		}
		Helper_826250(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x826890,
	//  objdump): clears params+0x30 through
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode (journal 0x33, writing pair[0]
	//  back); tail decrease (@0x48CD50).
	static void State_826890(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		uint32_t pair[2] = {0, params[0x30 / sizeof(uint32_t)]};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
		node->_86B4B0(0x33);
		params[0x30 / sizeof(uint32_t)] = pair[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13D (@0x8268F0,
	//  objdump): triggers global script 0x12A
	//  (@0x86A340, null args) on this node; tail decrease
	//  (@0x48CD50).
	static void State_8268F0(ScriptThread* thread, void*)
	{
		Trig86A340(ScriptThread::CurrentScriptNode, 0x12A, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@0x82A900,
	//  objdump; call-order reconstruction): direct-sends
	//  (@0x869E60) script -2 to the CacheScriptNode
	//  params+0x290 node with buf {0}; a nonzero buffer
	//  result journals 0x40 (params+0x12C = 1), otherwise
	//  journals 0x40 alone; runs Helper_829FC0, stores method
	//  information pairing Handler_8265A0 ->
	//  Handler_827510 with GlobalScriptsArray[285] via
	//  @0x48CE10 (field_4 = 0) when no saved callstack ref is
	//  pending; tail decrease (@0x48CD50).
	static void State_82A900(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		int sendBuf[1] = {0};
		SendScript869E60(
			(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x290),
			-2, sendBuf);
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0x40);
			node->m_Parameters[0x12C / sizeof(uint32_t)] =
				sendBuf[0] != 0 ? 1 : 0;
		}
		Helper_829FC0(thread);
		if (!thread->HasCallStackRef())
		{
			thread->StoreMethodInformation(&Handler_8265A0, 0, &Handler_827510,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[285]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13F (@0x826910,
	//  objdump; call-order reconstruction): journals
	//  0xDB, polls a property (@0x869E80), journals 0xE5,
	//  polls again, ListType Clone (@0x8717D0) into a
	//  temp, journals 0x3A, Deletes the temp
	//  (@0x8718D0); tail decrease (@0x48CD50).
	static void State_826910(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xDB);
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			node->_86B4B0(0xE5);
			PollWord_869E80(node, 1, poll);
			node->_86B4B0(0x3A);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x140 (@0x826A10,
	//  objdump): journals 0x44, then triggers global
	//  script 0x7E (@0x86A340, null args) five times on
	//  this node (native loop over five slots);
	//  tail decrease (@0x48CD50).
	static void State_826A10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x44);
			for (int i = 0; i < 5; ++i)
				Trig86A340(node, 0x7E, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x141 (@0x826AA0,
	//  objdump; call-order reconstruction): journals
	//  0x44, triggers global script 0xDB (@0x86A340)
	//  five times, reads property 0xF5 (@0x86A6A0),
	//  polls property 0x3E, re-reads 0xF5 and triggers
	//  0x12C on it, reads 0xF5 twice more and triggers
	//  0x12C again; tail decrease (@0x48CD50).
	static void State_826AA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x44);
			for (int i = 0; i < 5; ++i)
				Trig86A340(node, 0xDB, nullptr);
			uint32_t propF5 = 0;
			node->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
			uint32_t poll3E = 0;
			PollWord_869E80(node, 0x3E, poll3E);
			Trig86A340((Node*)(uintptr_t)propF5, 0x12C, nullptr);
			node->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
			node->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
			Trig86A340((Node*)(uintptr_t)propF5, 0x12C, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x142 (@826C10,
	//  objdump; call-order reconstruction): journals
	//  0xE1, triggers global script 0xE6 (@0x86A340, null
	//  args) on this node, journals 0x41; tail decrease
	//  (@0x48CD50).
	static void State_826C10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xE1);
			Trig86A340(node, 0xE6, nullptr);
			node->_86B4B0(0x41);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x143 (@826CB0,
	//  objdump; call-order reconstruction): journals
	//  0xE1, triggers global script 0xE6 (@0x86A340, null
	//  args) on this node, journals 0x41; tail decrease
	//  (@0x48CD50).
	static void State_826CB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xE1);
			Trig86A340(node, 0xE6, nullptr);
			node->_86B4B0(0x41);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x82A9A0,
	//  objdump): runs Helper_829FC0(thread); tail decrease
	//  (@0x48CD50).
	static void State_82A9A0(ScriptThread* thread, void*)
	{
		Helper_829FC0(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x145 (@0x826D50,
	//  objdump): GetWorldPos (@0x88CA80) on this node,
	//  TriggerScript (0x32, 0x32, {pos vec3, 2.0f})
	//  (@0x86A2B0) on this node (buffer reconstructed
	//  from the aliased stores), journals 0x3A three
	//  times, triggers global script 0xDF (@0x86A340,
	//  null args) on this node; tail decrease
	//  (@0x48CD50).
	static void State_826D50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			Vector4f vec;
			node->GetWorldPos(vec);
			const float two = 2.0f;
			int trigBuf[4] = { (int)*(const uint32_t*)&vec.x,
			                   (int)*(const uint32_t*)&vec.y,
			                   (int)*(const uint32_t*)&vec.z,
			                   (int)*(const uint32_t*)&two };
			node->TriggerScript(0x32, 0x32, (const uint8_t*)trigBuf);
			node->_86B4B0(0x3A);
			node->_86B4B0(0x3A);
			node->_86B4B0(0x3A);
			Trig86A340(node, 0xDF, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x146 (@0x826E50,
	//  objdump; call-order reconstruction): flags three
	//  param nodes via Helper_62E140 under
	//  CommonScriptNode interleaved with polls of
	//  properties 0x5A and 0x5B (@0x869E80); tail
	//  decrease (@0x48CD50).
	static void State_826E50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			auto flagStep = [&](int off)
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int target = (int)params[off / sizeof(uint32_t)];
				Helper_62E140SC(thread, &target);
				ScriptThread::CurrentScriptNode = node;
			};
			flagStep(0x30);
			uint32_t poll = 0;
			PollWord_869E80(node, 0x5A, poll);
			flagStep(0x34);
			flagStep(0x38);
			PollWord_869E80(node, 0x5B, poll);
			flagStep(0x3C);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x147 (@0x829390,
	//  objdump): journals 0x42/0x30/0x2F/0x3A, triggers
	//  global script 0xE6 (@0x86A340, null args) on this
	//  node; tail decrease (@0x48CD50).
	static void State_829390(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x42);
			node->_86B4B0(0x30);
			node->_86B4B0(0x2F);
			node->_86B4B0(0x3A);
			Trig86A340(node, 0xE6, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x147 (@0x826F40,
	//  objdump; documented reconstruction): builds a
	//  zero-vec4 buffer from a float pool word, polls a
	//  sound property (@0x869E80), direct-sends
	//  (@0x869E60) twice with the vec4 buffers, stores a
	//  float into slot1, journals 0x43 (params+0x138 =
	//  result word), journals 0xE1, triggers global
	//  script 0xE6 (@0x86A340), journals 0xDC twice
	//  around HasPropertyId (@0x86A130) + two polls,
	//  stores floats into slots 5-7, runs the
	//  @0x629AD0 pair helper storing into a slot word,
	//  and triggers global script 0xF6 twice; tail
	//  decrease (@0x48CD50). Dense float-buffer stores
	//  are reconstructed from the native call order.
	static void State_826F40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			float zeroF = 0.0f;
			int vecBuf[4] = {0, 0, 0, 0};
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			SendScript869E60(node, 0, vecBuf);
			SendScript869E60(node, 0, vecBuf);
			*reinterpret_cast<float*>(&thread->CurrentLocalSlot(1)) = zeroF;
			node->_86B4B0(0x43);
			params[0x138 / sizeof(uint32_t)] = poll;
			node->_86B4B0(0xE1);
			Trig86A340(node, 0xE6, nullptr);
			node->_86B4B0(0xDC);
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			((Entity*)node)->HasPropertyId(hasBuf);
			PollWord_869E80(node, 0, poll);
			PollWord_869E80(node, 1, poll);
			node->_86B4B0(0xDC);
			node->_86B4B0(0xDC);
			*reinterpret_cast<float*>(&thread->CurrentLocalSlot(5)) = zeroF;
			*reinterpret_cast<float*>(&thread->CurrentLocalSlot(6)) = zeroF;
			*reinterpret_cast<float*>(&thread->CurrentLocalSlot(7)) = zeroF;
			Trig86A340(node, 0xF6, nullptr);
			Trig86A340(node, 0xF6, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x147 (@0x8291A0,
	//  objdump; call-order reconstruction): journals
	//  0x42, triggers global script 0x132 (@0x86A340),
	//  journals 0x30/0x2F/0x3A, triggers 0xE6, journals
	//  0x3A, TriggerScript (0x4F, 0xE0, buf)
	//  (@0x86A2B0), journals 0x3A, direct-sends
	//  (@0x869E60), journals 0x3A, triggers global script
	//  0x134; tail decrease (@0x48CD50). Buffer contents
	//  are the documented aliased reconstruction.
	static void State_8291A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x42);
			Trig86A340(node, 0x132, nullptr);
			node->_86B4B0(0x30);
			node->_86B4B0(0x2F);
			node->_86B4B0(0x3A);
			Trig86A340(node, 0xE6, nullptr);
			node->_86B4B0(0x3A);
			int trigBuf[1] = { (int)(uintptr_t)node };
			node->TriggerScript(0x4F, 0xE0, (const uint8_t*)trigBuf);
			node->_86B4B0(0x3A);
			SendScript869E60(node, 0, nullptr);
			node->_86B4B0(0x3A);
			Trig86A340(node, 0x134, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x148 (@0x8274A0,
	//  objdump): journals 0xE1, triggers global script
	//  0xE6 (@0x86A340, null args) on this node; tail
	//  decrease (@0x48CD50).
	static void State_8274A0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xE1);
			Trig86A340(node, 0xE6, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x149 (@0x8275C0,
	//  objdump): journals 0x2C, params+0xC4 = 1; tail
	//  decrease (@0x48CD50).
	static void State_8275C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0x2C);
			node->m_Parameters[0xC4 / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x14A (@0x830ED0,
	//  objdump; call-order reconstruction): runs the
	//  @0x62E110 flag helper on params+0xA8 under
	//  CommonScriptNode, polls property 1 on the node+0x40
	//  object (@0x869E80), then flags params+0xAC via
	//  Helper_62E140SC when the poll equals 0x19 and via
	//  Helper_62E110SC otherwise (native @0x830F43 branch),
	//  then sets
	//  properties 0x28 (CallPropertySetter @0x86A6C0)
	//  and AddScriptProperty (@0x869EA0) several times
	//  with float buffer values from the native stores,
	//  polls again and AddScriptProperty twice more,
	//  TriggerScript (0x49, 0xFB, buf) (@0x86A2B0),
	//  journals 0x27, TriggerScript (0x49, 0xFB) again;
	//  tail decrease (@0x48CD50). Float buffer values
	//  are zero-initialised reconstructions.
	static void State_830ED0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			{
				int target = (int)ParamWord(node, 0xA8);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110SC(thread, &target);
			}
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			{
				int target = (int)ParamWord(node, 0xAC);
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				if (poll == 0x19)
					Helper_62E140SC(thread, &target);
				else
					Helper_62E110SC(thread, &target);
				ScriptThread::CurrentScriptNode = node;
			}
			float fbuf = 0.0f;
			node->CallPropertySetter(0x28, &fbuf);
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
			{
				node->AddScriptProperty(0, (const uint32_t*)&fbuf);
				node->AddScriptProperty(1, (const uint32_t*)&fbuf);
				node->AddScriptProperty(2, (const uint32_t*)&fbuf);
			}
			node->CallPropertySetter(0x28, &fbuf);
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
			{
				node->AddScriptProperty(3, (const uint32_t*)&fbuf);
				node->AddScriptProperty(4, (const uint32_t*)&fbuf);
				node->AddScriptProperty(5, (const uint32_t*)&fbuf);
			}
			PollWord_869E80(node, 0, poll);
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(6, (const uint32_t*)&fbuf);
			PollWord_869E80(node, 0, poll);
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(7, (const uint32_t*)&fbuf);
			int trigBuf[1] = { (int)(uintptr_t)node };
			node->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
			node->_86B4B0(0x27);
			node->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x14B (@0x8275F0,
	//  objdump): journals 0x3A, stores the params+0x114
	//  list65 chain element at index 0x1C (elemSize65 ×
	//  0x1C offset) into args word 0; tail decrease
	//  (@0x48CD50).
	static void State_8275F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0x3A);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			Node* const elem = ElemAt(
				node->m_Parameters[0x114 / sizeof(uint32_t)], 0x1C, list65);
			if (args)
				*(uint32_t*)args = (uint32_t)(uintptr_t)elem;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x14C (@0x827630,
	//  objdump): journals 0xF, params+0x50 = 0, triggers
	//  global script 0x67 (@0x86A340, null args) on the
	//  params+0x1C node; a saved callstack ref bails,
	//  otherwise triggers 0x67 on the params+0x20 node;
	//  tail decrease (@0x48CD50).
	static void State_827630(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0xF);
			params[0x50 / sizeof(uint32_t)] = 0;
			Trig86A340((Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)],
			           0x67, nullptr);
			if (!thread->HasCallStackRef())
			{
				Trig86A340((Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)],
				           0x67, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x14D (@0x82EF20,
	//  objdump): triggers global script 0x67
	//  (@0x86A340, null args) on this node, journals
	//  0x3A, triggers global script 0xE6 (null args) on
	//  this node, stores method information pairing
	//  Handler_82D730 -> Handler_82B070 with
	//  GlobalScriptsArray[285] (@0xA3BC18) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_82EF20(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			Trig86A340(node, 0x67, nullptr);
			node->_86B4B0(0x3A);
			Trig86A340(node, 0xE6, nullptr);
		}
		thread->StoreMethodInformation(&Handler_82D730, -1, &Handler_82B070,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x14D (@0x8276B0,
	//  objdump; call-order reconstruction): flags param
	//  nodes via Helper_62E140SC under CommonScriptNode,
	//  AddScriptProperty (0x869EA0) twice, direct-sends
	//  (@0x869E60), journals 0x3A, triggers global script
	//  0xDF (@0x86A340, null args) on this node; tail
	//  decrease (@0x48CD50).
	static void State_8276B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			auto flagStep = [&](int off)
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int target = (int)params[off / sizeof(uint32_t)];
				Helper_62E140SC(thread, &target);
				ScriptThread::CurrentScriptNode = node;
			};
			flagStep(0x30);
			flagStep(0x34);
			uint32_t zero = 0;
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
			{
				node->AddScriptProperty(0, &zero);
				node->AddScriptProperty(1, &zero);
			}
			SendScript869E60(node, 0, nullptr);
			node->_86B4B0(0x3A);
			Trig86A340(node, 0xDF, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x14E (@0x8277C0,
	//  objdump): triggers global script 0xE6
	//  (@0x86A340, null args) on this node; tail decrease
	//  (@0x48CD50).
	static void State_8277C0(ScriptThread* thread, void*)
	{
		Trig86A340(ScriptThread::CurrentScriptNode, 0xE6, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x14F (@0x827800,
	//  objdump): triggers global script 0xE6
	//  (@0x86A340, null args) on this node; tail decrease
	//  (@0x48CD50).
	static void State_827800(ScriptThread* thread, void*)
	{
		Trig86A340(ScriptThread::CurrentScriptNode, 0xE6, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x150 (@0x827840,
	//  objdump): stores 2 into local slot 0
	//  ([[thread+8]+4] + CurrentLocalIndex*4), then the
	//  DecreaseStateMessageCount tail (@0x48CD50).
	static void State_827840(ScriptThread* thread, void*)
	{
		if (thread && thread->GetCurrentStackElement())
		{
			const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
			thread->StackSlotAt(slotOffset + 0) = 2;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x151 (@0x82A9F0,
	//  objdump; call-order reconstruction): journals
	//  0xDC, triggers global script 0xF7 (@0x86A340),
	//  journals 0xDC again, triggers 0xF7 again, stores
	//  method information pairing Handler_827510 ->
	//  Handler_829470 with GlobalScriptsArray[285] via
	//  @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50).
	static void State_82A9F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xDC);
			Trig86A340(node, 0xF7, nullptr);
			node->_86B4B0(0xDC);
			Trig86A340(node, 0xF7, nullptr);
		}
		thread->StoreMethodInformation(&Handler_827510, 0, &Handler_829470,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x152 (@0x827860,
	//  objdump; call-order reconstruction): journals
	//  0xDC, triggers global script 0xF7 (@0x86A340),
	//  journals 0xDC again, direct-sends (@0x869E60),
	//  journals 0xD6, direct-sends again; tail decrease
	//  (@0x48CD50).
	static void State_827860(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0xDC);
			Trig86A340(node, 0xF7, nullptr);
			node->_86B4B0(0xDC);
			SendScript869E60(node, 0, nullptr);
			node->_86B4B0(0xD6);
			SendScript869E60(node, 0, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x153 (@0x82AAE0,
	//  objdump; call-order reconstruction): flags param
	//  nodes via Helper_62E140SC under CommonScriptNode,
	//  AddScriptProperty (0x869EA0) twice with float
	//  buffer values, triggers global script 0xE6
	//  (@0x86A340), journals 0xF, triggers 0x67 twice,
	//  polls properties and triggers 0x67 again, stores
	//  method information pairing Handler_827510 ->
	//  Handler_828E00 with GlobalScriptsArray[285] via
	//  @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50).
	static void State_82AAE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			auto flagStep = [&](int off)
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int target = (int)params[off / sizeof(uint32_t)];
				Helper_62E140SC(thread, &target);
				ScriptThread::CurrentScriptNode = node;
			};
			flagStep(0x30);
			flagStep(0x34);
			float fbuf = 0.0f;
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
			{
				node->AddScriptProperty(0, (const uint32_t*)&fbuf);
				node->AddScriptProperty(1, (const uint32_t*)&fbuf);
			}
			Trig86A340(node, 0xE6, nullptr);
			node->_86B4B0(0xF);
			Trig86A340(node, 0x67, nullptr);
			Trig86A340(node, 0x67, nullptr);
			uint32_t poll = 0;
			PollWord_869E80(node, 0x1B, poll);
			PollWord_869E80(node, 0x1B, poll);
			Trig86A340(node, 0x67, nullptr);
		}
		thread->StoreMethodInformation(&Handler_827510, 0, &Handler_828E00,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x154 (@0x827B70,
	//  objdump; documented reconstruction): polls
	//  properties on this node (@0x869E80) in a journal
	//  0x21/0x22/0x23/0x24 sequence, converts direction
	//  vec4s via GetPos (@0x483620) / GetOrient
	//  (@0x483680) with SetPos (@0x88D6C0) /
	//  SetOrient (@0x88DB20) writes between float-buffer
	//  stages; tail decrease (@0x48CD50). The dense
	//  float stages are reconstructed from the native
	//  call order (documented deviation).
	static void State_827B70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t poll = 0;
			for (int rep = 0; rep < 2; ++rep)
			{
				for (int i = 0; i < 6; ++i)
					PollWord_869E80(node, (uint32_t)i, poll);
				node->_86B4B0(0x21);
				node->_86B4B0(0x22);
				node->_86B4B0(0x23);
				node->_86B4B0(0x24);
				for (int i = 0; i < 5; ++i)
					PollWord_869E80(node, (uint32_t)i, poll);
			}
			Vector4f pos;
			node->GetPos(pos);
			node->SetPos(pos);
			float orient[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			node->GetOrient(*reinterpret_cast<Orientation*>(orient));
			node->SetOrient(*reinterpret_cast<const Orientation*>(orient));
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x155 (@0x828B90,
	//  objdump; call-order reconstruction): flags param
	//  nodes via Helper_62E140SC under CommonScriptNode
	//  interleaved with polls of properties
	//  0x5A/0x5B/0x5C/0x5D (@0x869E80) on this node;
	//  tail decrease (@0x48CD50).
	static void State_828B90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			auto flagStep = [&](int off)
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int target = (int)params[off / sizeof(uint32_t)];
				Helper_62E140SC(thread, &target);
				ScriptThread::CurrentScriptNode = node;
			};
			flagStep(0x30);
			flagStep(0x34);
			flagStep(0x38);
			flagStep(0x3C);
			uint32_t poll = 0;
			PollWord_869E80(node, 0x5A, poll);
			flagStep(0x40);
			PollWord_869E80(node, 0x5B, poll);
			flagStep(0x44);
			PollWord_869E80(node, 0x5C, poll);
			flagStep(0x48);
			PollWord_869E80(node, 0x5D, poll);
			flagStep(0x4C);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x156 (@828D50,
	//  objdump): stores 2 into thread local slot 0
	//  directly ([[thread+8]+4][CurrentLocalOffset+0]
	//  via [0xA3B760]); tail decrease (@0x48CD50).
	static void State_828D50(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x157 (@828D70,
	//  objdump): stores 2 into thread local slot 0
	//  directly ([[thread+8]+4][CurrentLocalOffset+0]
	//  via [0xA3B760]); tail decrease (@0x48CD50).
	static void State_828D70(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(0) = 2;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x158 (@0x82ACA0,
	//  objdump; call-order reconstruction): runs
	//  Helper_829DE0 (emitter-life tail), triggers global
	//  scripts 0xE6 and 0xF7 (@0x86A340) on this node,
	//  triggers 0xF7 again; tail decrease (@0x48CD50).
	static void State_82ACA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Helper_829DE0(thread);
		if (node)
		{
			Trig86A340(node, 0xE6, nullptr);
			Trig86A340(node, 0xF7, nullptr);
			Trig86A340(node, 0xF7, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x159 (@0x828D90,
	//  objdump): when params+0x13C is zero: journals
	//  0x3A, triggers global script 0xE6 (@0x86A340) on
	//  the params+0x24 node with buf {params+0x114 list
	//  chain element 0 word, -1}; tail decrease
	//  (@0x48CD50).
	static void State_828D90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters &&
		    node->m_Parameters[0x13C / sizeof(uint32_t)] == 0)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x3A);
			DataType* const list65 = (DataType*)GlobalScriptsArray[65];
			Node* const elem = ElemAt(params[0x114 / sizeof(uint32_t)], 0, list65);
			int trigBuf[2] = { (int)(uintptr_t)elem, -1 };
			Trig86A340((Node*)(uintptr_t)params[0x24 / sizeof(uint32_t)],
			           0xE6, trigBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x15A (@82D6C0,
	//  objdump): stores method information pairing
	//  Handler_82C800 -> Handler_82BC10 on this node with
	//  GlobalScriptsArray[285] via @0x48CDF0 (field_4 = -1);
	//  tail decrease (@0x48CD50).
	static void State_82D6C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_82C800, -1, &Handler_82BC10,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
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

	//  Purpose: genericres (GlobalScriptsArray[251], two
	//  entity words) ReturnNew (@0x87AE70) / Delete
	//  (@0x87AE10) modelling (vehicle_navigator precedent).
	static void GenericResReturnNew(int& slot)
	{
		slot = (int)(uintptr_t)new uint32_t[2]();
	}

	static void GenericResDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	//  Purpose: pair-flag helper @0x62E140 (bird_root
	//  Helper_62E140 precedent): bails when the target
	//  equals the common node's params+0x84 word, when
	//  its params+0x88 word is nonzero, or when null;
	//  otherwise sets the target Disable flag bit.
	//  Purpose: vehicle sound child-resolver @0x826250 (cdecl
	//  (thread, dummy); called at the tail of State_8266A0 with
	//  CurrentScriptNode set). Resolves the emitter/light children by
	//  name (FindNode_Impl @0x88EB60) under the node+0x40 object and
	//  stores them into params slots, journalling each with
	//  Node::_86B4B0 and bailing whenever a find leaves a saved
	//  callstack ref ([thread+0x3C], HasCallStackRef here):
	//    0x5C "Exhaust_emitter_01" (0x12)
	//    0x60 "Exhaust_emitter_02" (0x13)
	//    0x2B journal, params+0xC0 = 0x2B,
	//    0x68 "LeftWheel_emitter" (0x15)
	//    0x6C "RightWheel_emitter" (0x16)
	//    0x58 "Dust_Emitter" (0x11)
	//    (unnamed) "Engine_Emitter" -> base for the next two
	//    0x70 "Smoke_Engine" (0x17)
	//    0x74 "FlickerLight" (0x18)
	//  Then it flags the params+0x78..+0x94 children through
	//  Helper_62E140SC under CommonScriptNode (0xA3B590), in native
	//  order: 0x78, 0x7C, 0x80, 0x84, 0x88, then 0x7C<-0x8C,
	//  0x78<-0x90, 0x7C<-0x94, each gated on the first slot being
	//  nonzero and followed by the same ref check.
	//  Deviation: the native tail of the 0x68/0x6C blocks calls
	//  ParticleSystem::SetEmitterLifeTime (1.2f, @0x826180) on
	//  params+0x118/+0x11C; ParticleSystem.h is not available in this
	//  translation unit (script-header include rule), so those calls
	//  are noted but not emitted.
	static void Helper_826250(ScriptThread* thread)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params =
			(node && node->m_Parameters) ? node->m_Parameters : nullptr;
		if (!params)
			return;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);

		int findArgs[2] = {0, 0};
		auto findChild = [&](Node* receiver, const char* name) -> Node*
		{
			findArgs[0] = 0;
			findArgs[1] = (int)(uintptr_t)name;
			if (receiver)
				receiver->FindNode_Impl(findArgs);
			return (Node*)(uintptr_t)findArgs[0];
		};
		auto storeFind = [&](Node* receiver, const char* name, int journal,
		                     int slot) -> Node*
		{
			Node* const found = findChild(receiver, name);
			node->_86B4B0((uint32_t)journal);
			params[slot / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
			return found;
		};

		storeFind(node40, "Exhaust_emitter_01", 0x12, 0x5C);
		if (thread->HasCallStackRef()) return;
		storeFind(node40, "Exhaust_emitter_02", 0x13, 0x60);
		if (thread->HasCallStackRef()) return;

		node->_86B4B0(0x2B);
		params[0xC0 / sizeof(uint32_t)] = 0x2B;
		if (storeFind(node40, "LeftWheel_emitter", 0x15, 0x68) != nullptr)
		{
			//  Native: ParticleSystem::SetEmitterLifeTime(params+0x118, 1.2f)
		}
		if (thread->HasCallStackRef()) return;
		if (storeFind(node40, "RightWheel_emitter", 0x16, 0x6C) != nullptr)
		{
			//  Native: ParticleSystem::SetEmitterLifeTime(params+0x11C, 1.2f)
		}
		if (thread->HasCallStackRef()) return;

		storeFind(node40, "Dust_Emitter", 0x11, 0x58);
		if (thread->HasCallStackRef()) return;

		Node* const base = findChild(node40, "Engine_Emitter");
		if (thread->HasCallStackRef()) return;
		if (base)
		{
			storeFind(base, "Smoke_Engine", 0x17, 0x70);
			if (thread->HasCallStackRef()) return;
			storeFind(base, "FlickerLight", 0x18, 0x74);
			if (thread->HasCallStackRef()) return;
		}

		auto flagStep = [&](int gateOff, int valueOff) -> bool
		{
			if (params[gateOff / sizeof(uint32_t)] == 0)
				return true;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int target = (int)params[valueOff / sizeof(uint32_t)];
			Helper_62E140SC(thread, &target);
			return !thread->HasCallStackRef();
		};
		if (!flagStep(0x78, 0x78)) return;
		if (!flagStep(0x7C, 0x7C)) return;
		if (!flagStep(0x80, 0x80)) return;
		if (!flagStep(0x84, 0x84)) return;
		if (!flagStep(0x88, 0x88)) return;
		if (!flagStep(0x7C, 0x8C)) return;
		if (!flagStep(0x78, 0x90)) return;
		if (!flagStep(0x7C, 0x94)) return;
	}

	//  Purpose: vehicle sound setup helper @0x8297C0 (cdecl
	//  (thread, out); called from State_82A8B0 with
	//  CurrentScriptNode set): resolves the vehicle sound node graph
	//  and writes 1 to *out when every lookup succeeds (0 on the
	//  first missing child). Sequence: ListType::ReturnNew
	//  (@0x4C8A50) into a temp; find "Vehicles" on the Cache
	//  params+0x344 node then "Sedan" under it into params+0x2C
	//  (journal 6); find "Single Emitter"/"loop Emitter" on this node
	//  into params+0x18/+0x1C (journals 1/2); find "LoopPlaceholder"
	//  under params+0x1C into params+0x28 (journal 5 twice); find
	//  "Wheels Emitter"/"Collision Emitter" into params+0x20/+0x24
	//  (journals 3/4); copy seven elements of the Cache params+0x404
	//  list (indices 0x0B-0x11) into params+0x30/0x34/0x3C/0x44/0x40/
	//  0x48/0x4C journaling 0xE1 on the Cache and 7/8/0xA/0xC/0xB/0xD/
	//  0xE; clone/delete the Cache params+0x408 list head into
	//  params+0x38 (journal 0xE2 on the Cache, 9 on the node); resolve
	//  ten named light/sprite children under the node+0x40 object into
	//  params+0x78..0x94/0xA8/0xAC (journals 0x19-0x20/0x25/0x26); then
	//  journal 0x0F, clear params+0x50 and write *out = 1. Every find is
	//  followed by the saved-callstack-ref check ([thread+0x3C],
	//  HasCallStackRef here), which aborts the helper.
	static void Helper_8297C0(ScriptThread* thread, uint32_t* out)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params =
			(node && node->m_Parameters) ? node->m_Parameters : nullptr;
		if (!params)
			return;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);

		int findArgs[2] = {0, 0};
		auto findChild = [&](Node* receiver, const char* name) -> Node*
		{
			findArgs[0] = 0;
			findArgs[1] = (int)(uintptr_t)name;
			if (receiver)
				receiver->FindNode_Impl(findArgs);
			return (Node*)(uintptr_t)findArgs[0];
		};
		auto storeFind = [&](Node* receiver, const char* name, int journal,
		                     int slot) -> Node*
		{
			Node* const found = findChild(receiver, name);
			node->_86B4B0((uint32_t)journal);
			params[slot / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
			return found;
		};
		auto storeChain = [&](int index, int dstOff, int journal)
		{
			CacheScriptNode->_86B4B0(0xE1);
			node->_86B4B0((uint32_t)journal);
			params[dstOff / sizeof(uint32_t)] = (uint32_t)(uintptr_t)
				ElemAt(ParamWord(CacheScriptNode, 0x404), index, list65);
		};

		uint32_t tmp = 0;
		if (list65)
			list65->ReturnNew(&tmp);    //  @0x4C8A50

		Node* const vehicles = findChild(
			(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x344), "Vehicles");
		Node* const sedan = findChild(vehicles, "Sedan");
		node->_86B4B0(6);
		params[0x2C / sizeof(uint32_t)] = (uint32_t)(uintptr_t)sedan;
		if (thread->HasCallStackRef()) return;
		if (!sedan) { if (out) *out = 0; return; }

		{
			Node* const found = storeFind(node, "Single Emitter", 1, 0x18);
			if (thread->HasCallStackRef()) return;
			if (!found) { if (out) *out = 0; return; }
		}
		{
			Node* const found = storeFind(node, "loop Emitter", 2, 0x1C);
			if (thread->HasCallStackRef()) return;
			if (!found) { if (out) *out = 0; return; }
		}

		node->_86B4B0(5);
		params[0x28 / sizeof(uint32_t)] = 0;
		{
			Node* const found = findChild(
				(Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)],
				"LoopPlaceholder");
			node->_86B4B0(5);
			params[0x28 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)found;
		}
		if (thread->HasCallStackRef()) return;

		{
			Node* const found = storeFind(node, "Wheels Emitter", 3, 0x20);
			if (thread->HasCallStackRef()) return;
			if (!found) { if (out) *out = 0; return; }
		}
		storeFind(node, "Collision Emitter", 4, 0x24);
		if (thread->HasCallStackRef()) return;

		storeChain(0x0B, 0x30, 7);
		storeChain(0x0C, 0x34, 8);
		storeChain(0x0D, 0x3C, 0xA);
		storeChain(0x0E, 0x44, 0xC);
		storeChain(0x0F, 0x40, 0xB);
		storeChain(0x10, 0x48, 0xD);
		storeChain(0x11, 0x4C, 0xE);

		CacheScriptNode->_86B4B0(0xE2);
		{
			const uint32_t chain408 = ParamWord(CacheScriptNode, 0x408);
			uint32_t base408 = 0;
			if (chain408)
			{
				const uint32_t mid = *(const uint32_t*)(uintptr_t)(chain408 + 4);
				if (mid)
					base408 = *(const uint32_t*)(uintptr_t)(mid + 4);
			}
			uint32_t working = base408
				? *(const uint32_t*)(uintptr_t)base408 : 0;
			if (list65)
			{
				list65->Clone((const int*)&working, (int*)&working);  //  @0x8717D0
				list65->Delete((char*)&tmp);                          //  @0x8718D0
			}
			node->_86B4B0(9);
			//  Native re-reads the cloned temp's head here; the port
			//  stores the cloned word (documented reconstruction).
			params[0x38 / sizeof(uint32_t)] = working;
		}

		storeFind(node40, "light_rear_narrow_1", 0x19, 0x78);
		if (thread->HasCallStackRef()) return;
		storeFind(node40, "light_rear_narrow_2", 0x1A, 0x7C);
		if (thread->HasCallStackRef()) return;
		storeFind(node40, "light_rear_wide_1", 0x1B, 0x80);
		if (thread->HasCallStackRef()) return;
		storeFind(node40, "light_rear_wide_2", 0x1C, 0x84);
		if (thread->HasCallStackRef()) return;
		storeFind(node40, "light_front_narrow_1", 0x1D, 0x88);
		if (thread->HasCallStackRef()) return;
		storeFind(node40, "light_front_narrow_2", 0x1E, 0x8C);
		if (thread->HasCallStackRef()) return;
		storeFind(node40, "light_front_wide_1", 0x1F, 0x90);
		if (thread->HasCallStackRef()) return;
		storeFind(node40, "light_front_wide_2", 0x20, 0x94);
		if (thread->HasCallStackRef()) return;
		storeFind(node40, "Light_Sprite01", 0x25, 0xA8);
		if (thread->HasCallStackRef()) return;
		storeFind(node40, "Light_Sprite02", 0x26, 0xAC);
		if (thread->HasCallStackRef()) return;

		node->_86B4B0(0x0F);
		params[0x50 / sizeof(uint32_t)] = 0;
		if (out)
			*out = 1;
	}

	//  Purpose: vehicle sound helper @0x829FC0 (cdecl (thread);
	//  called from State_82A900 and State_82A9A0 with
	//  CurrentScriptNode set): triggers global script 0x67 on the
	//  params+0x18/0x1C/0x20/0x24/0x28 nodes (setter 0x1DF = 0 on
	//  the 0x1C node), resetting params+0xC4/0xC8/0xCC/0x50 and
	//  journalling 0x2C/0x2D/0x2E/0x0F; then fires the list65 chain
	//  triggers (0x49, 0xFB) for params+0x58/0x5C/0x60 (Cache
	//  params+0x3F0 chain), the 0x118/0x11C pair for
	//  params+0x68/0x6C, and the params+0x70 block (chain trigger,
	//  send -2 into Cache params+0x254's child, trigger 0x4B/0xFD,
	//  journal 0x29, params+0xB8 = 0). Tail: send -2 with {this
	//  node} to the Cache params+0x2AC node. After every step the
	//  native checks the saved callstack ref ([thread+0x3C]) and
	//  bails; the port keeps that as HasCallStackRef().
	static void Helper_829FC0(ScriptThread* thread)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params =
			(node && node->m_Parameters) ? node->m_Parameters : nullptr;
		if (!params)
			return;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto trigParam = [&](int off) -> bool
		{
			Node* const target = (Node*)(uintptr_t)params[off / sizeof(uint32_t)];
			if (!target)
				return false;
			Trig86A340(target, 0x67, nullptr);
			return true;
		};
		auto chainTrig = [&](int dstOff, int index)
		{
			Node* const cache3F0 =
				(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x3F0);
			CacheScriptNode->_86B4B0(0xDC);
			Node* const elem = ElemAt((uint32_t)(uintptr_t)cache3F0,
			                          index, list65);
			int trigBuf[1] = { (int)params[dstOff / sizeof(uint32_t)] };
			if (elem)
				elem->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
		};

		if (trigParam(0x18) && thread->HasCallStackRef()) return;
		if (params[0x1C / sizeof(uint32_t)] != 0)
		{
			trigParam(0x1C);
			if (thread->HasCallStackRef()) return;
			uint32_t zero = 0;
			((Node*)(uintptr_t)params[0x1C / sizeof(uint32_t)])
				->CallPropertySetter(0x1DF, &zero);
		}
		if (trigParam(0x20) && thread->HasCallStackRef()) return;
		if (trigParam(0x24) && thread->HasCallStackRef()) return;
		if (trigParam(0x28) && thread->HasCallStackRef()) return;

		node->_86B4B0(0x2C);
		node->_86B4B0(0x2D);
		params[0xC4 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x2E);
		params[0xC8 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x0F);
		params[0xCC / sizeof(uint32_t)] = 0;
		params[0x50 / sizeof(uint32_t)] = 0;

		if (params[0x58 / sizeof(uint32_t)] != 0)
		{
			chainTrig(0x58, 40);
			if (thread->HasCallStackRef()) return;
		}
		if (params[0x5C / sizeof(uint32_t)] != 0)
		{
			chainTrig(0x5C, (int)params[0xC0 / sizeof(uint32_t)]);
			if (thread->HasCallStackRef()) return;
		}
		if (params[0x60 / sizeof(uint32_t)] != 0 &&
		    params[0xBC / sizeof(uint32_t)] != 0)
		{
			chainTrig(0x60, (int)params[0xC0 / sizeof(uint32_t)]);
		}
		if (params[0x68 / sizeof(uint32_t)] != 0 &&
		    params[0x118 / sizeof(uint32_t)] != 0)
		{
			int trigBuf[1] = { (int)params[0x68 / sizeof(uint32_t)] };
			((Node*)(uintptr_t)params[0x118 / sizeof(uint32_t)])
				->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
			if (thread->HasCallStackRef()) return;
		}
		if (params[0x6C / sizeof(uint32_t)] != 0 &&
		    params[0x11C / sizeof(uint32_t)] != 0)
		{
			int trigBuf[1] = { (int)params[0x6C / sizeof(uint32_t)] };
			((Node*)(uintptr_t)params[0x11C / sizeof(uint32_t)])
				->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
			if (thread->HasCallStackRef()) return;
		}
		if (params[0x70 / sizeof(uint32_t)] != 0)
		{
			chainTrig(0x70, 0x23);
			if (thread->HasCallStackRef()) return;
			Node* const cache254 =
				(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x254);
			Node* const sendTarget = cache254
				? (Node*)(uintptr_t)ParamWord(cache254, 0x18) : nullptr;
			int sendBuf[1] = { (int)params[0x70 / sizeof(uint32_t)] };
			SendScript869E60(sendTarget, -2, sendBuf);
			if (thread->HasCallStackRef()) return;
			((Node*)(uintptr_t)params[0x70 / sizeof(uint32_t)])
				->TriggerScript(0x4B, 0xFD, nullptr);
			if (thread->HasCallStackRef()) return;
			node->_86B4B0(0x29);
			params[0xB8 / sizeof(uint32_t)] = 0;
		}
		{
			Node* const sendTarget =
				(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x2AC);
			int sendBuf[1] = { (int)(uintptr_t)node };
			SendScript869E60(sendTarget, -2, sendBuf);
		}
	}

	//  Purpose: vehicle sound helper @0x829DE0 (cdecl
	//  (thread, dummy); called with CurrentScriptNode set, from
	//  Handler_82C800 gate 4, Handler_82D730 gate 4,
	//  State_82ACA0 and the 0x82A2F0 helper): reads the
	//  params+0x10C node's chain words at elemSize334*3 and
	//  elemSize334*2 (list type GlobalScriptsArray[334]
	//  @0xA3BCDC); a nonzero word journals 0xDC on
	//  CacheScriptNode and 0x3B/0x3C, then stores the list65
	//  chain element at index 0x0B/0x28 (mode 4/7/9) or
	//  0x29/0x2A otherwise into params+0x118/+0x11C; a zero word
	//  journals 0x3B/0x3C and stores 0. Finally each nonzero
	//  stored element is fed to ParticleSystem::SetEmitterLifeTime
	//  (1.2f, @0x826180) -- deferred here because ParticleSystem.h
	//  is not available in this translation unit (see the
	//  script-header include rule). The [node10C+0x360]/+0x380
	//  field reads follow the file's params-offset
	//  reconstruction (Handler_82AD60 chainWord precedent).
	static void Helper_829DE0(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params =
			(node && node->m_Parameters) ? node->m_Parameters : nullptr;
		if (!params)
			return;
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		Node* const node10C = (Node*)(uintptr_t)params[0x10C / sizeof(uint32_t)];
		const int32_t elem334 = ListElemSize(list334);
		const uint32_t chain = ParamWord(node10C, 0x360);
		const uint32_t base = chain
			? *(const uint32_t*)(uintptr_t)(chain + 4) : 0;
		auto chainWord = [&](int index) -> uint32_t
		{
			if (!base)
				return 0;
			return *(const uint32_t*)(uintptr_t)(
				base + (uint32_t)(elem334 * index) * 4);
		};
		const uint32_t mode = ParamWord(node10C, 0x380);
		const bool alt = (mode == 4 || mode == 7 || mode == 9);
		auto storeElem = [&](int index, int dstOff, int journal)
		{
			Node* const cache3F0 =
				(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x3F0);
			CacheScriptNode->_86B4B0(0xDC);
			node->_86B4B0((uint32_t)journal);
			params[dstOff / sizeof(uint32_t)] = (uint32_t)(uintptr_t)
				ElemAt((uint32_t)(uintptr_t)cache3F0, index, list65);
		};

		if (chainWord(3) != 0)
			storeElem(alt ? 0x0B : 0x29, 0x118, 0x3B);
		else
		{
			node->_86B4B0(0x3B);
			params[0x118 / sizeof(uint32_t)] = 0;
		}
		if (chainWord(2) != 0)
			storeElem(alt ? 0x28 : 0x2A, 0x11C, 0x3C);
		else
		{
			node->_86B4B0(0x3C);
			params[0x11C / sizeof(uint32_t)] = 0;
		}
		//  Native tail: SetEmitterLifeTime(1.2f) on both stored
		//  elements (@0x826180, ParticleSystem) -- not modelled.
	}

	//  Purpose: pair-flag helper @0x62E110 (Helper_62E140
	//  sibling): when the current node's params+0x88 word is
	//  zero and the target slot holds a node, clears that
	//  node's Disable flag (SetFlags(flags & 0xFFE) through the
	//  virtual @0x500BE0). The callers set CurrentScriptNode =
	//  CommonScriptNode first (0xA3B590). Port-side null guards.
	static void Helper_62E110SC(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		// Scene startup can leave optional sound targets unresolved.
		if (!Node::IsLiveRegisteredNode(target))
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xffe));
	}

	//  Purpose: second entry point for the vehicle sound helper
	//  @0x829DE0 (the thread handlers call it directly with a
	//  dummy second argument); forwards to Helper_829DE0.
	static void HelperStub829DE0(ScriptThread* thread)
	{
		Helper_829DE0(thread);
	}

	static void Helper_62E140SC(ScriptThread*, int* targetSlot)
	{
		Node* node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target == node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		// Scene startup can leave optional sound targets unresolved.
		if (!Node::IsLiveRegisteredNode(target))
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xffe) | 1));
	}

	//  Purpose: vehicle sound helper @0x82A2F0 (cdecl
	//  (thread, slot); the port call sites pass only the thread).
	//  Polls property 0xA1 on the params+0x10C node: when nonzero (and
	//  params+0xDC is clear) and the node's +0x298 vec4 has z > 0, it
	//  runs the params+0x98/+0x120 and +0x9C/+0x124 flag pairs through
	//  Helper_62E110SC under CommonScriptNode (with property 0x5A/0x5B
	//  polls between), journals 0x32 and sets params+0xDC = 1. A shared
	//  tail (also entered from the property-0xA8 poll) checks
	//  params+0xCC, polls property 0xB5 and, above 2.0f ([0x9B363C]),
	//  journals 0x2E, sets params+0xCC = 1, runs Helper_829DE0, triggers
	//  0xE6 on the slot node with {params+0x30/0x34, Cache params+0x224}
	//  when params+0x13C is zero, and triggers 0xF7 on the
	//  params+0x68/+0x6C nodes when the +0x118/+0x11C partners exist.
	//  Otherwise journals 0x32, clears params+0xDC and runs the
	//  62E140 flag pairs. Ends with journal 0x2E and params+0xCC =
	//  the saved flag.
	//  Deviations: the native reads raw fields [node10C+0x298] and
	//  [node10C+0x380] and dereferences its second argument; the port
	//  uses ParamWord for the fields and skips the 0xE6 trigger when
	//  the slot is null (documented reconstruction).
	static void HelperStub82A2F0(ScriptThread* thread, uint32_t* slot = nullptr)
	{
		if (!thread)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t* const params =
			(node && node->m_Parameters) ? node->m_Parameters : nullptr;
		if (!params)
			return;
		Node* const node10C = (Node*)(uintptr_t)params[0x10C / sizeof(uint32_t)];
		const uint32_t argNode = slot ? *slot : 0;
		int saved = 0;
		int busy = 0;

		// Returns false when the native would have returned early
		// (the saved-callstack-ref check after each step).
		auto commonBlock = [&](int vecOff) -> bool
		{
			if (params[0xCC / sizeof(uint32_t)] != 0)
			{
				busy = 1;
				saved = 1;
				return true;
			}
			uint32_t pw = 0;
			PollWord_869E80(node10C, 0xB5, pw);
			if (!(*reinterpret_cast<const float*>(&pw) > 2.0f))
				return true;
			node->_86B4B0(0x2E);
			params[0xCC / sizeof(uint32_t)] = 1;
			Helper_829DE0(thread);
			if (thread->HasCallStackRef()) return false;
			if (params[0x13C / sizeof(uint32_t)] == 0)
			{
				int trigBuf[2] = {
					(int)params[vecOff / sizeof(uint32_t)],
					(int)ParamWord(CacheScriptNode, 0x224) };
				if (argNode)
					Trig86A340((Node*)(uintptr_t)argNode, 0xE6, trigBuf);
				if (thread->HasCallStackRef()) return false;
			}
			if (params[0x68 / sizeof(uint32_t)] != 0 &&
			    params[0x118 / sizeof(uint32_t)] != 0)
			{
				int trigBuf[1] = { (int)params[0x68 / sizeof(uint32_t)] };
				Trig86A340((Node*)(uintptr_t)params[0x68 / sizeof(uint32_t)],
				           0xF7, trigBuf);
				if (thread->HasCallStackRef()) return false;
			}
			if (params[0x6C / sizeof(uint32_t)] != 0 &&
			    params[0x11C / sizeof(uint32_t)] != 0)
			{
				int trigBuf[1] = { (int)params[0x6C / sizeof(uint32_t)] };
				Trig86A340((Node*)(uintptr_t)params[0x6C / sizeof(uint32_t)],
				           0xF7, trigBuf);
				if (thread->HasCallStackRef()) return false;
			}
			return true;
		};
		auto flagPair = [&](int gateOff)
		{
			if (params[gateOff / sizeof(uint32_t)] == 0)
				return true;
			int target = (int)params[gateOff / sizeof(uint32_t)];
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110SC(thread, &target);
			return !thread->HasCallStackRef();
		};

		uint32_t pollA1 = 0;
		PollWord_869E80(node10C, 0xA1, pollA1);
		if (pollA1 != 0)
		{
			//  Native +0x298 vec4 read: only z (+0x2A0) is compared.
			const uint32_t vecZ = ParamWord(node10C, 0x2A0);
			if (params[0xDC / sizeof(uint32_t)] == 0 &&
			    *reinterpret_cast<const float*>(&vecZ) > 0.0f)
			{
				if (params[0x98 / sizeof(uint32_t)] != 0 &&
				    params[0x120 / sizeof(uint32_t)] != 0)
				{
					if (!flagPair(0x98)) return;
					uint32_t p = 0;
					PollWord_869E80(node10C, 0x5A, p);
					int target = (int)p;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110SC(thread, &target);
					if (thread->HasCallStackRef()) return;
				}
				if (params[0x9C / sizeof(uint32_t)] != 0 &&
				    params[0x124 / sizeof(uint32_t)] != 0)
				{
					if (!flagPair(0x9C)) return;
					uint32_t p = 0;
					PollWord_869E80(node10C, 0x5B, p);
					int target = (int)p;
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					Helper_62E110SC(thread, &target);
					if (thread->HasCallStackRef()) return;
				}
				node->_86B4B0(0x32);
				params[0xDC / sizeof(uint32_t)] = 1;
			}
			if (!commonBlock(0x30)) return;
		}

		uint32_t pollA8 = 0;
		PollWord_869E80(node10C, 0xA8, pollA8);
		if (pollA8 != 0)
		{
			if (!commonBlock(0x34)) return;
		}
		else if (busy == 0 && params[0x12C / sizeof(uint32_t)] == 0)
		{
			node->_86B4B0(0x32);
			params[0xDC / sizeof(uint32_t)] = 0;
			if (params[0x98 / sizeof(uint32_t)] != 0)
			{
				int target = (int)params[0x98 / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140SC(thread, &target);
				if (thread->HasCallStackRef()) return;
				uint32_t p = 0;
				PollWord_869E80(node10C, 0x5A, p);
				target = (int)p;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140SC(thread, &target);
				if (thread->HasCallStackRef()) return;
			}
			if (params[0x9C / sizeof(uint32_t)] != 0)
			{
				int target = (int)params[0x9C / sizeof(uint32_t)];
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140SC(thread, &target);
				if (thread->HasCallStackRef()) return;
				uint32_t p = 0;
				PollWord_869E80(node10C, 0x5B, p);
				target = (int)p;
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E140SC(thread, &target);
				if (thread->HasCallStackRef()) return;
			}
		}
		node->_86B4B0(0x2E);
		params[0xCC / sizeof(uint32_t)] = (uint32_t)saved;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Vehicle_sound_ctrl", "Node", false, true);

		//  *(inst+0x60) = 0x8265A0 (native ctor).
		inst->SetField60(&Handler_8265A0);

		inst->AddMember(0x5c2, (char*)"100.000000", 0);
		inst->AddMember(0x5c3, nullptr, 0);
		inst->AddMember(0x5c4, nullptr, 0);
		inst->AddMember(0x5c5, nullptr, 0);
		inst->AddMember(0x5c6, nullptr, 0);
		inst->AddMember(0x5c7, nullptr, 0);
		inst->AddMember(0x5c8, nullptr, 0);
		inst->AddMember(0x5c9, nullptr, 0);
		inst->AddMember(0x5ca, nullptr, 0);
		inst->AddMember(0x5cb, nullptr, 0);
		inst->AddMember(0x5cc, nullptr, 0);
		inst->AddMember(0x5cd, nullptr, 0);
		inst->AddMember(0x5ce, nullptr, 0);
		inst->AddMember(0x5cf, nullptr, 0);
		inst->AddMember(0x5d0, nullptr, 0);
		inst->AddMember(0x5d1, (char*)"false", 0);
		inst->AddMember(0x5d2, (char*)"false", 0);
		inst->AddMember(0x5d3, nullptr, 0);
		inst->AddMember(0x5d4, nullptr, 0);
		inst->AddMember(0x5d5, nullptr, 0);
		inst->AddMember(0x5d6, nullptr, 0);
		inst->AddMember(0x5d7, nullptr, 0);
		inst->AddMember(0x5d8, nullptr, 0);
		inst->AddMember(0x5d9, nullptr, 0);
		inst->AddMember(0x5da, nullptr, 0);
		inst->AddMember(0x5db, nullptr, 0);
		inst->AddMember(0x5dc, nullptr, 0);
		inst->AddMember(0x5dd, nullptr, 0);
		inst->AddMember(0x5de, nullptr, 0);
		inst->AddMember(0x5df, nullptr, 0);
		inst->AddMember(0x5e0, nullptr, 0);
		inst->AddMember(0x5e1, nullptr, 0);
		inst->AddMember(0x5e2, nullptr, 0);
		inst->AddMember(0x5e3, nullptr, 0);
		inst->AddMember(0x5e4, nullptr, 0);
		inst->AddMember(0x5e5, nullptr, 0);
		inst->AddMember(0x5e6, nullptr, 0);
		inst->AddMember(0x5e7, nullptr, 0);
		inst->AddMember(0x5e8, nullptr, 0);
		inst->AddMember(0x5e9, (char*)"false", 0);
		inst->AddMember(0x5ea, (char*)"false", 0);
		inst->AddMember(0x5eb, (char*)"false", 0);
		inst->AddMember(0x5ec, (char*)"false", 0);
		inst->AddMember(0x5ed, nullptr, 0);
		inst->AddMember(0x5ee, nullptr, 0);
		inst->AddMember(0x5ef, nullptr, 0);
		inst->AddMember(0x5f0, nullptr, 0);
		inst->AddMember(0x5f1, nullptr, 0);
		inst->AddMember(0x5f2, nullptr, 0);
		inst->AddMember(0x5f3, (char*)"false", 0);
		inst->AddMember(0x5f4, (char*)"false", 0);
		inst->AddMember(0x5f5, nullptr, 0);
		inst->AddMember(0x5f6, nullptr, 0);
		inst->AddMember(0x5f7, nullptr, 0);
		inst->AddMember(0x5f8, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x5fb, nullptr, 0);
		inst->AddMember(0x5fc, nullptr, 0);
		inst->AddMember(0x5fd, nullptr, 0);
		inst->AddMember(0x5fe, nullptr, 0);
		inst->AddMember(0x5ff, (char*)"true", 0);
		inst->AddMember(0x600, (char*)"true", 0);
		inst->AddMember(0x601, (char*)"true", 0);
		inst->AddMember(0x602, (char*)"false", 0);
		inst->AddMember(0x603, (char*)"false", 0);
		inst->AddMember(0x604, (char*)"-1000", 0);
		inst->AddMember(0x605, (char*)"-1000", 0);
		inst->AddMember(0x606, (char*)"false", 0);
		inst->AddMember(0x607, (char*)"true", 0);

		inst->AddMethod(0x11e, &Handler_826200, &State_82A9C0);
		inst->AddMethod(0x11f, &Handler_827510, &State_827590);
		inst->AddMethod(0x12a, &Handler_827510, &State_827A00);
		inst->AddMethod(0x136, &Handler_82C800, &State_82D6F0);
		inst->AddMethod(0x138, &Handler_82B070, &State_82F6E0);
		inst->AddMethod(0x138, &Handler_82BC10, &State_82F740);
		inst->AddMethod(0x138, &Handler_82F7A0, &State_830030);
		inst->AddMethod(0x138, &Handler_82C800, &State_830090);
		inst->AddMethod(0x139, &Handler_82B070, &State_82F710);
		inst->AddMethod(0x139, &Handler_82BC10, &State_82F770);
		inst->AddMethod(0x139, &Handler_82F7A0, &State_830060);
		inst->AddMethod(0x139, &Handler_82C800, &State_8300C0);
		inst->AddMethod(0x13a, &Handler_8265A0, &State_82A8B0);
		inst->AddMethod(0x13b, &Handler_8265A0, &State_8266A0);
		inst->AddMethod(0x13c, &Handler_8265A0, &State_826890);
		inst->AddMethod(0x13d, &Handler_8265A0, &State_8268F0);
		inst->AddMethod(0x13e, &Handler_8265A0, &State_82A900);
		inst->AddMethod(0x13f, &Handler_8265A0, &State_826910);
		inst->AddMethod(0x140, &Handler_8265A0, &State_826A10);
		inst->AddMethod(0x141, &Handler_8265A0, &State_826AA0);
		inst->AddMethod(0x142, &Handler_8265A0, &State_826C10);
		inst->AddMethod(0x143, &Handler_8265A0, &State_826CB0);
		inst->AddMethod(0x144, &Handler_8265A0, &State_82A9A0);
		inst->AddMethod(0x145, &Handler_8265A0, &State_826D50);
		inst->AddMethod(0x146, &Handler_8265A0, &State_826E50);
		inst->AddMethod(0x147, &Handler_82D730, &State_829390);
		inst->AddMethod(0x147, &Handler_8265A0, &State_826F40);
		inst->AddMethod(0x147, &Handler_82C800, &State_8291A0);
		inst->AddMethod(0x148, &Handler_8265A0, &State_8274A0);
		inst->AddMethod(0x149, &Handler_827510, &State_8275C0);
		inst->AddMethod(0x14a, &Handler_827510, &State_830ED0);
		inst->AddMethod(0x14b, &Handler_827510, &State_8275F0);
		inst->AddMethod(0x14c, &Handler_827510, &State_827630);
		inst->AddMethod(0x14d, &Handler_82D730, &State_82EF20);
		inst->AddMethod(0x14d, &Handler_827510, &State_8276B0);
		inst->AddMethod(0x14e, &Handler_827510, &State_8277C0);
		inst->AddMethod(0x14f, &Handler_827510, &State_827800);
		inst->AddMethod(0x150, &Handler_827510, &State_827840);
		inst->AddMethod(0x151, &Handler_827510, &State_82A9F0);
		inst->AddMethod(0x152, &Handler_827510, &State_827860);
		inst->AddMethod(0x153, &Handler_827510, &State_82AAE0);
		inst->AddMethod(0x154, &Handler_827510, &State_827B70);
		inst->AddMethod(0x155, &Handler_827510, &State_828B90);
		inst->AddMethod(0x156, &Handler_827510, &State_828D50);
		inst->AddMethod(0x157, &Handler_827510, &State_828D70);
		inst->AddMethod(0x158, &Handler_827510, &State_82ACA0);
		inst->AddMethod(0x159, &Handler_827510, &State_828D90);
		inst->AddMethod(0x15a, &Handler_82C800, &State_82D6C0);

		inst->AddLocal(&Handler_8265A0, nullptr);
		inst->AddLocal(&Handler_8265A0, tNUMBER);
		inst->AddLocal(&Handler_8265A0, tINTEGER);
		inst->AddLocal(&Handler_8265A0, nullptr);
		inst->AddLocal(&Handler_8265A0, nullptr);
		inst->AddLocal(&Handler_8265A0, tVECTOR);
		inst->AddLocal(&Handler_8265A0, tQUATERNION);
		inst->AddLocal(&Handler_826200, nullptr);
		inst->AddLocal(&Handler_827510, tINTEGER);
		inst->AddLocal(&Handler_827510, nullptr);
		inst->AddLocal(&Handler_827510, nullptr);
		inst->AddLocal(&Handler_827510, tNUMBER);
		inst->AddLocal(&Handler_827510, tNUMBER);
		inst->AddLocal(&Handler_827510, tNUMBER);
		inst->AddLocal(&Handler_827510, tNUMBER);
		inst->AddLocal(&Handler_827510, tNUMBER);
		inst->AddLocal(&Handler_828E00, nullptr);
		inst->AddLocal(&Handler_8305E0, tTRUTH);
		inst->AddLocal(&Handler_8305E0, tNUMBER);
		inst->AddLocal(&Handler_8305E0, tNUMBER);
		inst->AddLocal(&Handler_8300F0, nullptr);
		inst->AddLocal(&Handler_8300F0, tNUMBER);
		inst->AddLocal(&Handler_82F7A0, nullptr);
		inst->AddLocal(&Handler_82F7A0, tNUMBER);
		inst->AddLocal(&Handler_82F7A0, tNUMBER);
		inst->AddLocal(&Handler_82F7A0, tNUMBER);
		inst->AddLocal(&Handler_82F7A0, tNUMBER);
		inst->AddLocal(&Handler_82C800, tTRUTH);
		inst->AddLocal(&Handler_82C800, tINTEGER);
		inst->AddLocal(&Handler_82C800, nullptr);
		inst->AddLocal(&Handler_82C800, tNUMBER);
		inst->AddLocal(&Handler_82C800, tNUMBER);
		inst->AddLocal(&Handler_82C800, tTRUTH);
		inst->AddLocal(&Handler_82C800, tNUMBER);
		inst->AddLocal(&Handler_82C800, tNUMBER);
		inst->AddLocal(&Handler_82D730, tTRUTH);
		inst->AddLocal(&Handler_82D730, tTRUTH);
		inst->AddLocal(&Handler_82D730, tINTEGER);
		inst->AddLocal(&Handler_82D730, nullptr);
		inst->AddLocal(&Handler_82D730, tINTEGER);
		inst->AddLocal(&Handler_82D730, tNUMBER);
		inst->AddLocal(&Handler_82D730, tNUMBER);
		inst->AddLocal(&Handler_82D730, tNUMBER);
		inst->AddLocal(&Handler_82D730, tNUMBER);
		inst->AddLocal(&Handler_82D730, tTRUTH);
		inst->AddLocal(&Handler_82D730, tINTEGER);
		inst->AddLocal(&Handler_82D730, tNUMBER);
		inst->AddLocal(&Handler_82D730, tNUMBER);
		inst->AddLocal(&Handler_82D730, tTRUTH);
		inst->AddLocal(&Handler_82D730, tNUMBER);
		inst->AddLocal(&Handler_82EFB0, nullptr);
		inst->AddLocal(&Handler_82EFB0, tNUMBER);
		inst->AddLocal(&Handler_82EFB0, tNUMBER);
		inst->AddLocal(&Handler_82EFB0, tTRUTH);
		inst->AddLocal(&Handler_82EFB0, tINTEGER);
		inst->AddLocal(&Handler_82B070, tNUMBER);
		inst->AddLocal(&Handler_82B070, tNUMBER);
		inst->AddLocal(&Handler_82B070, tINTEGER);
		inst->AddLocal(&Handler_82B070, tTRUTH);
		inst->AddLocal(&Handler_82B070, nullptr);
		inst->AddLocal(&Handler_82B070, tNUMBER);
		inst->AddLocal(&Handler_82BC10, nullptr);
		inst->AddLocal(&Handler_82BC10, tNUMBER);
		inst->AddLocal(&Handler_82BC10, tNUMBER);
		inst->AddLocal(&Handler_82BC10, nullptr);
		inst->AddLocal(&Handler_82BC10, tNUMBER);
		inst->AddLocal(&Handler_82BC10, tTRUTH);
		inst->AddLocal(&Handler_82BC10, tNUMBER);
		inst->AddLocal(&Handler_82BC10, tNUMBER);
		inst->AddLocal(&Handler_82BC10, tNUMBER);
		inst->AddLocal(&Handler_82BC10, tNUMBER);
		inst->AddLocal(&Handler_82BC10, tNUMBER);
		inst->AddLocal(&Handler_82BC10, tNUMBER);
		inst->AddLocal(&Handler_82BC10, tTRUTH);
		inst->AddLocal(&Handler_829470, nullptr);
		inst->AddLocal(&Handler_82AD60, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

Vehicle_sound_ctrl::Create();
