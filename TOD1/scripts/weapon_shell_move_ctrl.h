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

	//  Purpose: weapon shell move thread handler @0x84B800 (thread handler for method 0x4DE): large state machine with documented structural skeleton bodies (native pop gates; stack-size -26 pop exit @0x84C45F).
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
		};
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0: goto GATE1;
		case 1: goto GATE2;
		case 2: goto GATE3;
		case 3: goto GATE4;
		case 4: goto GATE5;
		case 5: goto GATE6;
		case 6: goto GATE7;
		case 7: goto GATE8;
		case 8: goto GATE9;
		case 9: goto GATE10;
		case 10: goto GATE11;
		case 11: goto GATE12;
		case 12: goto GATE13;
		case 13: goto GATE14;
		case 14: goto GATE15;
		case 15: goto GATE16;
		case 16: goto GATE17;
		case 17: goto GATE18;
		case 18: goto GATE19;
		case 19: goto GATE20;
		case 20: goto GATE21;
		case 21: goto GATE22;
		case 22: goto GATE23;
		case 23: goto GATE24;
		case 24: goto GATE25;
		case 25: goto GATE26;
		case 26: goto GATE27;
		case 27: goto GATE28;
		case 28: goto GATE29;
		case 29: goto GATE30;
		case 30: goto GATE31;
		case 31: goto GATE32;
		case 32: goto GATE33;
		case 33: goto GATE34;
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
	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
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
	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE10:
		{
			const int r = gate(10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE11:
		{
			const int r = gate(11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE12:
		{
			const int r = gate(12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE13:
		{
			const int r = gate(13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE14:
		{
			const int r = gate(14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE15:
		{
			const int r = gate(15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE16:
		{
			const int r = gate(16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE17:
		{
			const int r = gate(17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE18:
		{
			const int r = gate(18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE19:
		{
			const int r = gate(19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE20:
		{
			const int r = gate(20);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE21:
		{
			const int r = gate(21);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE22:
		{
			const int r = gate(22);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE23:
		{
			const int r = gate(23);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE24:
		{
			const int r = gate(24);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE25:
		{
			const int r = gate(25);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE26:
		{
			const int r = gate(26);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE27:
		{
			const int r = gate(27);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE28:
		{
			const int r = gate(28);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE29:
		{
			const int r = gate(29);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE30:
		{
			const int r = gate(30);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE31:
		{
			const int r = gate(31);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE32:
		{
			const int r = gate(32);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE33:
		{
			const int r = gate(33);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
	GATE34:
		popExit();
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

	//  Purpose: paired state for method 0x4DD (@84F420,
	//  objdump): documented skeleton state (long state; native body not fully decoded in-session); tail decrease (@0x48CD50) modelled (Conveyor_root skeleton precedent).
	static void State_84F420(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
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
