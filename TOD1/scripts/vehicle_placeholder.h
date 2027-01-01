// vehicle_placeholder script class. Native ctor @0x8238E0: Scriptbaked
// ctor 0x48A530 ("vehicle_placeholder", "PlaceHolder", 0, 1),
// field_60 = 0x816700, 74 AddMember calls (native order),
// 40 AddMethod calls (push order state, thread, id) and
// 63 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x55: thread 0x816700, state 0x816C30
//   method 0xd7: thread 0x81EA20, state 0x81A570
//   method 0x105: thread 0x816700, state 0x816BE0
//   method 0x13a: thread 0x816700, state 0x81CF70
//   method 0x13b: thread 0x816700, state 0x816890
//   method 0x13c: thread 0x816700, state 0x81D000
//   method 0x13e: thread 0x816700, state 0x8214C0
//   method 0x144: thread 0x816700, state 0x81CF90
//   method 0x161: thread 0x816700, state 0x820830
//   method 0x164: thread 0x816700, state 0x816C50
//   method 0x17b: thread 0x81EA20, state 0x81A450
//   method 0x184: thread 0x81EA20, state 0x81A300
//   method 0x192: thread 0x816700, state 0x816A10
//   method 0x19c: thread 0x81EA20, state 0x81A730
//   method 0x19c: thread 0x81E120, state 0x823760
//   method 0x19d: thread 0x81EA20, state 0x81A770
//   method 0x19d: thread 0x81E120, state 0x81E850
//   method 0x19f: thread 0x81EA20, state 0x81A530
//   method 0x1a0: thread 0x816700, state 0x816D60
//   method 0x1a2: thread 0x81EA20, state 0x81AA10
//   method 0x1d6: thread 0x816700, state 0x81CFB0
//   method 0x1d7: thread 0x816700, state 0x81D440
//   method 0x1da: thread 0x816700, state 0x816A90
//   method 0x1e7: thread 0x816700, state 0x816880
//   method 0x1f4: thread 0x816700, state 0x816D40
//   method 0x236: thread 0x81EA20, state 0x81A980
//   method 0x236: thread 0x81E120, state 0x816D90
//   method 0x237: thread 0x81EA20, state 0x81A9C0
//   method 0x237: thread 0x81E120, state 0x816DC0
//   method 0x239: thread 0x816700, state 0x816BB0
//   method 0x23c: thread 0x816700, state 0x8169B0
//   method 0x2ab: thread 0x81EA20, state 0x8224F0
//   method 0x300: thread 0x81E120, state 0x823720
//   method 0x302: thread 0x81EA20, state 0x822930
//   method 0x305: thread 0x821780, state 0x81A260
//   method 0x30b: thread 0x816700, state 0x81DCE0
//   method 0x30c: thread 0x81E120, state 0x821730
//   method 0x30d: thread 0x81E8F0, state 0x81E9F0
//   method 0x30e: thread 0x81EA20, state 0x822350
//   method 0x30f: thread 0x81EA20, state 0x822900
class vehicle_placeholder : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x816700
	//  (field_60; thread handler for methods
	//  0x55/0x105/0x13A-0x13E/0x144/0x161/0x164/0x192/
	//  0x1A0/0x1D6/0x1D7/0x1DA/0x1E7/0x1F4/0x239/0x23C/
	//  0x30B, objdump): states 1/2 pop-wait via
	//  @0x48E8F0(2) when a saved callstack ref exists
	//  (result 1 returns, -1 Deletes the slot handles,
	//  decrements the stack size by 24 and pops, other
	//  results/no-ref fall into the park epilogue;
	//  default state takes the Delete/pop exit). State 0
	//  adjusts by 24 (@0x48E6A0), ReturnNews slot1 and
	//  slot12 (GlobalScriptsArray[251] @0x87AE70), stores
	//  the {0,0,0,1} pool vec4 into slots 4-7, ReturnNews
	//  slot14 (GlobalScriptsArray[255] @0x87AE70) and
	//  slot18 (GlobalScriptsArray[334] list type), then
	//  the park epilogue (state=1, sleep flags,
	//  scene-time read, sleep-until -1).
	static void Handler_816700(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		DataType* const list334 = (DataType*)GlobalScriptsArray[334];
		auto popExit = [&]()
		{
			GenericResDeletePH(thread->StackSlotAt(slotOffset + 1));
			GenericResDeletePH(thread->StackSlotAt(slotOffset + 12));
			GenericResDeletePH(thread->StackSlotAt(slotOffset + 14));
			if (list334)
				list334->Delete((char*)&thread->StackSlotAt(slotOffset + 18));
			for (int i = 0; i < 24; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(24);
			GenericResReturnNewPH(thread->StackSlotAt(slotOffset + 1), (DataType*)GlobalScriptsArray[251]);
			thread->StackSlotAt(slotOffset + 4) = 0;
			thread->StackSlotAt(slotOffset + 5) = 0;
			thread->StackSlotAt(slotOffset + 6) = 0;
			const float oneF = 1.0f;
			thread->StackSlotAt(slotOffset + 7) =
				(int)*(const uint32_t*)&oneF;
			GenericResReturnNewPH(thread->StackSlotAt(slotOffset + 12), (DataType*)GlobalScriptsArray[251]);
			GenericResReturnNewPH(thread->StackSlotAt(slotOffset + 14), (DataType*)GlobalScriptsArray[255]);
			if (list334)
				list334->ReturnNew(&thread->StackSlotAt(slotOffset + 18));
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


	//  Purpose: Model::SetActiveTextureSet (@0x884150)
	//  body replicated against the Model layout slot at
	//  +0x64 (trailer_ctrl precedent): if changed,
	//  StoreProperty(11, &old, tINTEGER), store the new
	//  set, set m_Id._3. Getter mirror @0x884140 reads
	//  the same slot.
	static unsigned short GetActiveTextureSet_884140(Node* node)
	{
		return node ? *(const uint16_t*)((const char*)node + 0x64) : 0;
	}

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

	//  Purpose: placeholder thread handler @0x81EA20
	//  (thread handler for methods 0xD7/0x17B/0x184/
	//  0x19C/0x19F/0x1A2/0x236/0x237/0x302/0x30E/0x30F,
	//  objdump): 39-state machine (jump table @0x81FF38)
	//  over thread local slots (slot0 flag, slot1
	//  GSA[334] list, slot2 word, slot3f float, slot4
	//  counter, slot5 GSA[251] clone, slot6 cursor,
	//  slot8 GSA[251] clone, slot14 word pad, slot15f,
	//  slot16f, slot17 counter, slot18 flag, slot19 flag,
	//  slot20f). State 0 adjusts by 21 (@0x48E6A0),
	//  ReturnNew slot1 (@0x4C8A50 on GSA[334]) and slots
	//  5/8 (@0x87AE70 on GSA[251]; GenericResReturnNewPH
	//  modelling), slot0 = 1, Helper_62E180 pair {this
	//  node, Common params+0xAC word} under
	//  CommonScriptNode. Gate pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits (Delete slot1
	//  GSA[334] @0x8718D0, Delete slots5/8, dec21
	//  @0x81FEF4), 1 returns). Body: Helper_62E180 pair
	//  {this node, 4} (gate pop(2)). params+0xE0 float <
	//  params+0xE4 float skips to the prop-0x28 block;
	//  else journal 0xDC on CacheScriptNode,
	//  TriggerScript (0x49, 0xFB) on the Cache
	//  params+0x3F0 chain element (stride 0x8C,
	//  documented ElemAt reconstruction) buf {this node}
	//  (gate pop(3)); send -2 to Cache params+0x254
	//  node's params+0x18 node buf {this node} (gate
	//  pop(4)); send -2 to Cache params+0x2AC node buf
	//  {this node} (gate pop(5)). Prop-0x28 block:
	//  nonzero params+0x20 with zero params+0xFC polls
	//  prop 4 on the Common params+0x84 node's
	//  params+0x58 node (mismatch sets prop 0x28 = 0.0f
	//  on params+0x20 node's params+0x98 node); nonzero
	//  params+0xFC copies prop 0x28 from params+0x148
	//  node to that +0x98 node. params+0x20 node's
	//  params+0x54 -> +0xA8 node nonzero runs
	//  Helper_62E110 (gate pop(6)), then setter 0x28 =
	//  0.0f and AddScriptProperty (@0x869EA0) 4 = 0.0f,
	//  6 = 20.0f ([0x9B3BA0]), 7 = 1 on it; its +0xAC node
	//  nonzero repeats Helper_62E110 (gate pop(7)) with
	//  the same setter/AddProp writes. Send block:
	//  params+0x20 node's params+0x48 node, send -2 to
	//  Cache params+0x290 node (buf {word, 0, this node},
	//  documented reconstruction), Helper_62F5D0 with the
	//  send-result buf, send
	//  -0x1E (@0x869E60) on the +0x48 node, Delete slot1
	//  (gate pop(8)). ResetIgnoreList (@0x88F490) on
	//  params+0x20 node (gate pop(9)); nonzero
	//  params+0x110 IgnoreNode (@0x88F4D0) buf {word} on
	//  params+0x20 node (gate pop(0xA)). Second send
	//  block: send -2 Cache+0x290 buf {0, this node},
	//  Helper_62F5D0, Delete slot1 then slot1 =
	//  send-result word (gate pop(0xB)); send -0x12 to
	//  params+0x20 node's params+0x48 node buf {slot1}
	//  (gate pop(0xC)); TriggerScript (0x44, 0xAE) on
	//  the +0x48 node's params+0x2D0 node buf {+0x48 node,
	//  0} (documented reconstruction; gate pop(0xD)).
	//  params+0x114 nonzero with zero params+0xFC clears
	//  the local flag into gate pop(0xF) (states 14/15);
	//  otherwise state = 0xE + frame-wait (IsSceneTimeSynced
	//  ? TotalFrames+1 : NewFrameNumber+1). Gate pop(0xF)
	//  body: zero params+0x20 stores Handler_81EA20 ->
	//  Handler_81E120 (GSA[271] [0xA3BBE0]) (gate
	//  pop(0x10), state 16). AddScriptProperty 2 = 0 on
	//  params+0x20 node's params+0x54 node; nonzero
	//  params+0xFC + params+0x144 runs Helper_62E180 pair
	//  {params+0x144 word, 4} (gate pop(0x11), state 17).
	//  slot2 = params+0x20 node's params+0xAC word;
	//  nonzero copies prop 0x2D from params+0x144 node to
	//  slot2 node, GetPos (@0x483620) params+0x144 ->
	//  SetPos (@0x88D6C0) slot2 node; params+0xE4 >
	//  params+0xE0 runs Helper_62E1B0 pair {slot2 word, 4}
	//  (gate pop(0x12), state 18). Zero params+0x114:
	//  texture-set copy node -> params+0x20 node
	//  (@0x884140/@0x884150 mirrors), journals 0x2F/0x30,
	//  send -0xB to params+0x20 node buf {params+0x108,
	//  +0xE8, +0xEC, +0xF0, this node, slot1} (documented
	//  reconstruction; gate pop(0x13), state 19);
	//  Helper_815C10 on the
	//  params+0x20 node's params+0x4C node's +0xB0 float,
	//  result journaled 0x1F on that node and stored back
	//  (gate pop(0x14), state 20). slot0 = 0; prop 0x28
	//  read on params+0x20 node's params+0x98 node into
	//  slot3f; zero params+0xFC sets it 0.0f on that node,
	//  nonzero copies prop 0x28 from params+0x148 node;
	//  nonzero params+0x148 runs Helper_62E180 pair
	//  {word, 4} (gate pop(0x15), state 21). Nonzero
	//  params+0x118 sends -0x29 to params+0x20 node's
	//  params+0x4C node buf {params+0x11C, +0x120, +0x124f,
	//  +0x128f} (gate pop(0x16), state 22). slot4 = 0;
	//  params+0xE4 <= params+0xE0 goes to the timer set;
	//  else slot6 = -1, Delete+ReturnNew slot5, gate
	//  pop(0x18) (state 24) into clone loop 2: journal
	//  0x30, slot6++ bounded by params+0xF0 node count /
	//  [GSA372+0x24] (signed idiv); Delete slot5, Clone
	//  (@0x87AD80) inner element (params+0xF0 chain over
	//  GSA[372] [0xA3BD74], 2-word copy reconstruction);
	//  IsDisabled (@0x88C8D0) false loops; props
	//  0x287/0x288 reads (288 <= 287 loops); Helper_62E110
	//  pair {slot5 word} (gate pop(0x17), state 23);
	//  AddScriptProperty 0x15 = helper buf word, setter
	//  0x2B5 = slot4 word, setter 0x281 = (slot4 == 0),
	//  slot4++ capped at 3, trig 0x195 null args on
	//  slot5 node, gate pop(0x18) repeats. Timer set:
	//  Helper_62E180 pair {this node, 4} (gate pop(0x19),
	//  state 25); zero params+0x114 parks state = 0x1A +
	//  frame-wait. States 26/27 gate pop(0x1B) (shared
	//  tail: 1 returns, else pop exit) to the tail.
	//  Tail: send -0x2B on params+0x20 node's
	//  params+0x54 node null buf (gate pop(0x1C), state
	//  28); journals 0x39/4, params+0x114 = 0,
	//  params+0x24 = 0; nonzero params+0x20: send -0xF
	//  (params+0x138) to Cache+0x254->+0x3C node buf
	//  {word, params+0x20 node} (gate pop(0x1D), state
	//  29); trig 0x13E on params+0x20 node's params+0x18
	//  node (gate pop(0x1E), state 30). slot14 = 0,
	//  slot15f = 0.0f; params+0x20->+0x54->+0xAC node
	//  poll 8 (@0x869E80) into slot16f, AddProp 4 = 0.0f
	//  on +0xAC and +0xA8 nodes; slot17 = 0. Shared gates
	//  pop(0x22)/pop(0x24)/pop(0x26) (states 33-38) into
	//  the copy block: nonzero params+0x20 copies
	//  GetWorldPos/SetWorldPos (gate pop(0x1F), state 31)
	//  and GetWorldOrient/SetWorldOrient (gate pop(0x20),
	//  state 32); zero params+0x20 frame-waits at state
	//  0x25. slot18 = 0; trig 0x309 target-word result
	//  nonzero sets slot18 = 1; send -0x1F result nonzero
	//  sets slot18 = 1; slot19 = 0 then slot16f >
	//  prop-0x28(+0xA8 node) sets slot19 = 1. All-zero
	//  flags (params+0x12C, slot18, slot19 zero) with
	//  slot3f > prop-0x28(+0x98 node) sleeps state = 0x23
	//  + SetSleepTime(0.5f, false). Else slot15f +=
	//  TimePassed clamped to slot16f (AddProp 4 writes on
	//  +0xA8/+0xAC nodes, params+0xFC nonzero only), and
	//  slot20f = min(prop-0x28(+0x98) + TimePassed,
	//  slot3f) setter 0x28 on +0x98 node when slot3f
	//  exceeds it; slot17++; state = 0x21 + frame-wait.
	static void Handler_81EA20(ScriptThread* thread)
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
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		DataType* const type372 = (DataType*)GlobalScriptsArray[372];
		Node* const node20 = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];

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
			if (type334)
				type334->Delete((char*)&slotAt(1));
			GenericResDeletePH(slotAt(5));
			GenericResDeletePH(slotAt(8));
			for (int i = 0; i < 21; ++i)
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
		auto node54of20 = [&]() -> Node*
		{
			return node20 ? ParamNode(node20, 0x54) : nullptr;
		};
		auto propReadF = [&](Node* target, uint32_t propId) -> float
		{
			uint32_t word = 0;
			if (target)
				target->GetScriptEntityPropertyValue((int)propId, (uint8_t*)&word);
			return floatOf(word);
		};
		auto propSetterF = [&](Node* target, uint32_t propId, float value)
		{
			uint32_t word = bits(value);
			if (target)
				target->CallPropertySetter((unsigned short)propId, &word);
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
		case 14:
		case 15: goto GATE15;
		case 16: goto GATE16;
		case 17: goto GATE17;
		case 18: goto GATE18;
		case 19: goto GATE19;
		case 20: goto GATE20;
		case 21: goto GATE21;
		case 22: goto GATE22;
		case 23: goto GATE23;
		case 24: goto GATE24;
		case 25: goto GATE25;
		case 26:
		case 27: goto GATE27;
		case 28: goto GATE28;
		case 29: goto GATE29;
		case 30: goto GATE30;
		case 31: goto GATE31;
		case 32: goto GATE32;
		case 33:
		case 34: goto GATE34;
		case 35:
		case 36: goto GATE36;
		case 37:
		case 38: goto GATE38;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(21);
		if (type334)
			type334->ReturnNew(&slotAt(1));
		GenericResReturnNewPH(slotAt(5), (DataType*)GlobalScriptsArray[251]);
		GenericResReturnNewPH(slotAt(8), (DataType*)GlobalScriptsArray[251]);
		slotAt(0) = 1;
		{
			uint32_t pair[2] = {
				(uint32_t)(uintptr_t)node,
				ParamWord(CommonScriptNode, 0xAC)
			};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (!(paramF(0xE0) < paramF(0xE4)))
		{
			CacheScriptNode->_86B4B0(0xDC);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			int trigBuf[1] = { (int)(uintptr_t)node };
			if (elem)
				elem->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
		}
		else
			goto PROP28_BLOCK;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x18);
			int sendBuf[1] = { (int)(uintptr_t)node };
			SendScript869E60(sendTarget, -2, sendBuf);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const sendTarget = ParamNode(CacheScriptNode, 0x2AC);
			int sendBuf[1] = { (int)(uintptr_t)node };
			SendScript869E60(sendTarget, -2, sendBuf);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	PROP28_BLOCK:
		if (params[0x20 / sizeof(uint32_t)] != 0)
		{
			if (params[0xFC / sizeof(uint32_t)] == 0)
			{
				Node* const common84 = ParamNode(CommonScriptNode, 0x84);
				uint32_t poll4 = 0;
				PollWord_869E80(ParamNode(common84, 0x58), 4, poll4);
				if (params[0x20 / sizeof(uint32_t)] != poll4)
				{
					Node* const node98 = node20 ? ParamNode(node20, 0x98) : nullptr;
					propSetterF(node98, 0x28, 0.0f);
				}
			}
			else
			{
				Node* const node148 = (Node*)(uintptr_t)params[0x148 / sizeof(uint32_t)];
				const float value = propReadF(node148, 0x28);
				Node* const node98 = node20 ? ParamNode(node20, 0x98) : nullptr;
				propSetterF(node98, 0x28, value);
			}
			Node* const node54 = node54of20();
			Node* const node54A8 = node54 ? ParamNode(node54, 0xA8) : nullptr;
			if (node54A8)
			{
				int helperBuf[1] = { (int)(uintptr_t)node54A8 };
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, helperBuf);
			}
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node54 = node54of20();
			Node* const node54A8 = node54 ? ParamNode(node54, 0xA8) : nullptr;
			if (node54A8)
			{
				propSetterF(node54A8, 0x28, 0.0f);
				AddProp869EA0(node54A8, 4, 0);
				AddProp869EA0(node54A8, 6, (int)bits(20.0f));
				AddProp869EA0(node54A8, 7, 1);
			}
			Node* const node54AC = node54 ? ParamNode(node54, 0xAC) : nullptr;
			if (node54AC)
			{
				int helperBuf[1] = { (int)(uintptr_t)node54AC };
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E110(thread, helperBuf);
			}
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node54 = node54of20();
			Node* const node54AC = node54 ? ParamNode(node54, 0xAC) : nullptr;
			if (node54AC)
			{
				propSetterF(node54AC, 0x28, 0.0f);
				AddProp869EA0(node54AC, 4, 0);
				AddProp869EA0(node54AC, 6, (int)bits(20.0f));
				AddProp869EA0(node54AC, 7, 1);
			}
		}
		goto SEND290_A;

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto RESETIGNORE;

	SEND290_A:
		{
			Node* const node48 = node20 ? ParamNode(node20, 0x48) : nullptr;
			Node* const sendTarget = ParamNode(CacheScriptNode, 0x290);
			uint32_t sendBuf[3] = {
				(uint32_t)(uintptr_t)sendTarget, 0, (uint32_t)(uintptr_t)node
			};
			SendScript869E60(sendTarget, -2, sendBuf);
			//  Native buf = {0, CurrentScriptNode, send result}.
			uint32_t helperBuf[3] = { 0, (uint32_t)(uintptr_t)node, sendBuf[0] };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62F5D0(thread, helperBuf);
			slotAt(1) = (int)helperBuf[0];
			int sendBuf2[1] = { (int)helperBuf[0] };
			SendScript869E60(node48, -0x1E, sendBuf2);
			if (type334)
				type334->Delete((char*)&slotAt(1));
		}

	GATE8B:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	RESETIGNORE:
		if (node20)
			node20->ResetIgnoreList();

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x110 / sizeof(uint32_t)] != 0 && node20)
		{
			int ignoreBuf[1] = { (int)params[0x110 / sizeof(uint32_t)] };
			node20->IgnoreNode(ignoreBuf);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SEND290_B;

	GATE31:
		{
			const int r = gate(0x1F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto COPYBLOCK;

	SEND290_B:
		{
			Node* const sendTarget = ParamNode(CacheScriptNode, 0x290);
			uint32_t sendBuf[3] = {
				(uint32_t)(uintptr_t)sendTarget, 0, (uint32_t)(uintptr_t)node
			};
			SendScript869E60(sendTarget, -2, sendBuf);
			//  Native buf = {0, CurrentScriptNode, send result}.
			uint32_t helperBuf[3] = { 0, (uint32_t)(uintptr_t)node, sendBuf[0] };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62F5D0(thread, helperBuf);
			if (type334)
				type334->Delete((char*)&slotAt(1));
			slotAt(1) = (int)helperBuf[0];
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node48 = node20 ? ParamNode(node20, 0x48) : nullptr;
			int sendBuf[1] = { slotAt(1) };
			SendScript869E60(node48, -0x12, sendBuf);
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node48 = node20 ? ParamNode(node20, 0x48) : nullptr;
			Node* const target = node48 ? ParamNode(node48, 0x2D0) : nullptr;
			uint32_t trigBuf[2] = { (uint32_t)(uintptr_t)node48, 0 };
			if (target)
				target->TriggerScript(0x44, 0xAE, (const uint8_t*)trigBuf);
		}

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x114 / sizeof(uint32_t)] == 0 ||
		    params[0xFC / sizeof(uint32_t)] != 0)
		{
			frameWaitState(0xE);
			return;
		}

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x20 / sizeof(uint32_t)] == 0)
		{
			thread->StoreMethodInformation(&Handler_81EA20, -1, &Handler_81E120,
				node, (Scriptbaked*)GlobalScriptsArray[271]);
		}

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node20)
			AddProp869EA0(node54of20(), 2, 0);
		if (params[0xFC / sizeof(uint32_t)] == 0 ||
		    params[0x144 / sizeof(uint32_t)] == 0)
			goto BLOCK114;
		{
			uint32_t pair[2] = { params[0x144 / sizeof(uint32_t)], 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
		}

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotAt(2) = (int)(uintptr_t)(node20 ? ParamNode(node20, 0xAC) : nullptr);
		if (slotAt(2) != 0)
		{
			Node* const slot2Node = (Node*)(uintptr_t)slotAt(2);
			Node* const node144 = (Node*)(uintptr_t)params[0x144 / sizeof(uint32_t)];
			uint32_t prop2D = 0;
			if (node144)
				node144->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&prop2D);
			slot2Node->CallPropertySetter(0x2D, &prop2D);
			if (node144)
			{
				Vector4f pos;
				node144->GetPos(pos);
				float posF[4] = { pos.x, pos.y, pos.z, 0.0f };
				slot2Node->SetPos(*reinterpret_cast<Vector4f*>(posF));
			}
			if (paramF(0xE4) > paramF(0xE0))
			{
				uint32_t pair[2] = { (uint32_t)slotAt(2), 4 };
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				Helper_62E1B0(thread, pair);
			}
		}

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	BLOCK114:
		if (params[0x114 / sizeof(uint32_t)] == 0)
		{
			const unsigned short texSet = GetActiveTextureSet_884140(node);
			SetActiveTextureSet_884150(node20, texSet);
			node->_86B4B0(0x2F);
			node->_86B4B0(0x30);
			Node* const node48 = node20 ? ParamNode(node20, 0x48) : nullptr;
			uint32_t sendBuf[6] = {
				params[0x108 / sizeof(uint32_t)],
				params[0xE8 / sizeof(uint32_t)],
				params[0xEC / sizeof(uint32_t)],
				params[0xF0 / sizeof(uint32_t)],
				(uint32_t)(uintptr_t)node,
				(uint32_t)slotAt(1)
			};
			SendScript869E60(node48, -0xB, sendBuf);
		}

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node54 = node20 ? ParamNode(node20, 0x4C) : nullptr;
			float helperFloat = node54 ? floatOf(ParamWord(node54, 0xB0)) : 0.0f;
			ScriptThread::CurrentScriptNode = node;
			Helper_815C10(thread, &helperFloat);
			if (node54)
				node54->_86B4B0(0x1F);
			if (node54 && node54->m_Parameters)
				*reinterpret_cast<float*>(&node54->m_Parameters[0xB0 / sizeof(uint32_t)]) =
					helperFloat * (node54 ? floatOf(ParamWord(node54, 0xB0)) : 0.0f);
		}

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto PROP28_D;

	GATE31B:
		{
			const int r = gate(0x1F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto COPYBLOCK;

	PROP28_D:
		slotAt(0) = 0;
		{
			Node* const node98 = node20 ? ParamNode(node20, 0x98) : nullptr;
			slotF(3) = propReadF(node98, 0x28);
			if (params[0xFC / sizeof(uint32_t)] == 0)
			{
				propSetterF(node98, 0x28, 0.0f);
			}
			else
			{
				Node* const node148 = (Node*)(uintptr_t)params[0x148 / sizeof(uint32_t)];
				propSetterF(node98, 0x28, propReadF(node148, 0x28));
			}
		}
		if (params[0x148 / sizeof(uint32_t)] != 0)
		{
			uint32_t pair[2] = { params[0x148 / sizeof(uint32_t)], 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
		}

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x118 / sizeof(uint32_t)] != 0)
		{
			Node* const node4C = node20 ? ParamNode(node20, 0x4C) : nullptr;
			uint32_t sendBuf[4] = {
				params[0x11C / sizeof(uint32_t)],
				params[0x120 / sizeof(uint32_t)],
				params[0x124 / sizeof(uint32_t)],
				params[0x128 / sizeof(uint32_t)]
			};
			SendScript869E60(node4C, -0x29, sendBuf);
		}

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotAt(4) = 0;
		if (paramF(0xE4) <= paramF(0xE0))
			goto TIMERSET3;
		slotAt(6) = -1;
		GenericResDeletePH(slotAt(5));
		GenericResReturnNewPH(slotAt(5), (DataType*)GlobalScriptsArray[251]);

	GATE24:
		{
			const int r = gate(0x18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	LOOP2_HEAD:
		node->_86B4B0(0x30);
		slotAt(6) += 1;
		{
			Node* const listNode = (Node*)(uintptr_t)params[0xF0 / sizeof(uint32_t)];
			const int32_t divisor = ListElemSize(type372);
			const int32_t bound = divisor != 0 && listNode
				? (int32_t)ParamWord(listNode, 0x08) / divisor
				: 0;
			if (slotAt(6) >= bound)
				goto TIMERSET3;
			GenericResDeletePH(slotAt(5));
			Node* const elem = ElemAt(params[0xF0 / sizeof(uint32_t)],
				slotAt(6), type372);
			slotAt(5) = elem ? (int)(uintptr_t)new uint32_t[2]{
				*(const uint32_t*)(uintptr_t)elem,
				*(const uint32_t*)((const char*)elem + 4) } : 0;
			Node* const slot5Node = (Node*)(uintptr_t)slotAt(5);
			bool disabled = false;
			if (slot5Node)
				slot5Node->IsDisabled(&disabled);
			if (!disabled)
				goto LOOP2_HEAD;
			uint32_t prop287 = 0;
			uint32_t prop288 = 0;
			if (slot5Node)
			{
				slot5Node->GetScriptEntityPropertyValue(0x287, (uint8_t*)&prop287);
				slot5Node->GetScriptEntityPropertyValue(0x288, (uint8_t*)&prop288);
			}
			if (!(floatOf(prop288) > floatOf(prop287)))
				goto LOOP2_HEAD;
			int helperBuf[1] = { slotAt(5) };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, helperBuf);
		}

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const slot5Node = (Node*)(uintptr_t)slotAt(5);
			AddProp869EA0(slot5Node, 0x15, slotAt(1));
			uint32_t word4 = (uint32_t)slotAt(4);
			if (slot5Node)
				slot5Node->CallPropertySetter(0x2B5, &word4);
			const int32_t setter281 = slotAt(4) == 0 ? 1 : 0;
			uint32_t word281 = (uint32_t)setter281;
			if (slot5Node)
				slot5Node->CallPropertySetter(0x281, &word281);
			if (slotAt(4) < 3)
				slotAt(4) += 1;
			Trig86A340(slot5Node, 0x195, nullptr);
		}
		goto GATE24;

	TIMERSET3:
		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
		}

	GATE25:
		{
			const int r = gate(0x19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x114 / sizeof(uint32_t)] == 0)
		{
			frameWaitState(0x1A);
			return;
		}

	GATE27:
		if (thread->HasCallStackRef())
		{
			const int r = thread->PopFromStackAndSetCurrent(0x1B);
			if (r == 1)
				return;
		}
		popExit();
		return;

	GATE28:
		{
			const int r = gate(0x1C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto TAIL39;

	GATE34:
		{
			const int r = gate(0x22);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto COPYBLOCK;

	GATE36:
		{
			const int r = gate(0x24);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto COPYBLOCK;

	GATE38:
		{
			const int r = gate(0x26);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	TAIL39:
		node->_86B4B0(0x39);
		node->_86B4B0(4);
		params[0x114 / sizeof(uint32_t)] = 0;
		params[0x24 / sizeof(uint32_t)] = 0;
		if (params[0x20 / sizeof(uint32_t)] != 0)
		{
			if (params[0x138 / sizeof(uint32_t)] != 0)
			{
				Node* const sendTarget = ParamNode(
					ParamNode(CacheScriptNode, 0x254), 0x3C);
				uint32_t sendBuf[2] = {
					params[0x138 / sizeof(uint32_t)],
					params[0x20 / sizeof(uint32_t)]
				};
				SendScript869E60(sendTarget, -0xF, sendBuf);
			}

		GATE29:
			{
				const int r = gate(0x1D);
				if (r == -1) { popExit(); return; }
				if (r == 1) return;
			}
			{
				Node* const node18 = node20 ? ParamNode(node20, 0x18) : nullptr;
				if (node18)
					Trig86A340(node18, 0x13E, nullptr);
			}

		GATE30:
			{
				const int r = gate(0x1E);
				if (r == -1) { popExit(); return; }
				if (r == 1) return;
			}
		}
		slotAt(14) = 0;
		slotF(15) = 0.0f;
		{
			Node* const node54 = node54of20();
			Node* const node54AC = node54 ? ParamNode(node54, 0xAC) : nullptr;
			if (node54AC)
			{
				uint32_t poll8 = 0;
				PollWord_869E80(node54AC, 8, poll8);
				slotF(16) = floatOf(poll8);
				AddProp869EA0(node54AC, 4, 0);
				Node* const node54A8 = ParamNode(node54, 0xA8);
				AddProp869EA0(node54A8, 4, 0);
			}
		}
		slotAt(17) = 0;

	COPYBLOCK:
		if (params[0x20 / sizeof(uint32_t)] == 0)
		{
			frameWaitState(0x25);
			return;
		}
		if (node20)
		{
			Vector4f pos;
			node20->GetWorldPos(pos);
			int posWords[4] = {
				(int)bits(pos.x), (int)bits(pos.y), (int)bits(pos.z), 0
			};
			node->SetWorldPos(posWords);
		}

	GATE31C:
		{
			const int r = gate(0x1F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node20)
		{
			int quat[4] = {0, 0, 0, 0};
			node20->GetWorldOrient(quat);
			node->SetWorldOrient(*reinterpret_cast<Orientation*>(quat));
		}

	GATE32:
		{
			const int r = gate(0x20);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotAt(18) = 0;
		{
			Node* const node88 = (Node*)(uintptr_t)params[0x88 / sizeof(uint32_t)];
			if (node88)
			{
				uint32_t trig332 = 0;
				node88->GetScriptEntityPropertyValue(0x309, (uint8_t*)&trig332);
				if (trig332 != 0)
					slotAt(18) = 1;
			}
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x3C);
			int sendBuf[1] = { (int)(uintptr_t)node };
			SendScript869E60(sendTarget, -0x1F, sendBuf);
		}
		slotAt(19) = 0;
		{
			Node* const node54 = node54of20();
			Node* const node54A8 = node54 ? ParamNode(node54, 0xA8) : nullptr;
			if (node54A8)
			{
				const float value = propReadF(node54A8, 0x28);
				slotAt(19) = slotF(16) > value ? 1 : 0;
			}
		}
		if (params[0x12C / sizeof(uint32_t)] == 0 &&
		    slotAt(18) == 0 && slotAt(19) == 0)
		{
			Node* const node98 = node20 ? ParamNode(node20, 0x98) : nullptr;
			if (slotF(3) > propReadF(node98, 0x28))
			{
				thread->GetCurrentStackElement()->m_Current = 0x23;
				thread->SetSleepTime(0.5f, false);
				return;
			}
		}
		{
			Node* const node54 = node54of20();
			Node* const node54A8 = node54 ? ParamNode(node54, 0xA8) : nullptr;
			Node* const node54AC = node54 ? ParamNode(node54, 0xAC) : nullptr;
			if (node54A8 && params[0xFC / sizeof(uint32_t)] != 0)
			{
				if (slotF(16) > propReadF(node54A8, 0x28))
				{
					slotF(15) += Scene::TimePassed;
					if (slotF(15) > slotF(16))
						slotF(15) = slotF(16);
					AddProp869EA0(node54A8, 4, (int)bits(slotF(15)));
					AddProp869EA0(node54AC, 4, (int)bits(slotF(15)));
				}
			}
			Node* const node98 = node20 ? ParamNode(node20, 0x98) : nullptr;
			const float current28 = propReadF(node98, 0x28);
			if (slotF(3) > current28)
			{
				float value = current28 + Scene::TimePassed;
				if (value > slotF(3))
					value = slotF(3);
				slotF(20) = value;
				propSetterF(node98, 0x28, value);
			}
		}
		slotAt(17) += 1;
		frameWaitState(0x21);
	}



	//  Purpose: native @0x62E1B0 flag helper (cdecl
	//  (thread, pair): SetFlags((flags & ~pair[1]) &
	//  0xFFF) on pair[0]'s node via the @0x500BE0 thunk
	//  semantics; camera_sound_ctrl precedent).
	static void Helper_62E1B0(ScriptThread*, uint32_t pair[2])
	{
		if (!pair)
			return;
		Node* target = (Node*)(uintptr_t)pair[0];
		if (!target)
			return;
		const uint32_t mask = pair[1];
		target->SetFlags((int)((target->m_Flags.m_Flags & ~mask) & 0xFFF));
	}

	//  Purpose: native @0x62E140 flag helper (bird_root /
	//  character_root precedent): target = *targetSlot. Bail when
	//  target equals CurrentScriptNode's params+0x84 word, when its
	//  params+0x88 word is nonzero, or when target is null;
	//  otherwise target SetFlags((flags & 0xFFE) | 1) (sets the
	//  Disable bit 0). Callers set CurrentScriptNode before the call.
	static void Helper_62E140(ScriptThread*, int* targetSlot)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target = targetSlot
			? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if ((uint32_t)(uintptr_t)target ==
		    node->m_Parameters[0x84 / sizeof(uint32_t)])
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFE) | 1));
	}

	//  Purpose: placeholder thread handler @0x81E120
	//  (thread handler for methods 0x19C/0x19D/0x236/
	//  0x237/0x300/0x30C, objdump): 18-state genericres
	//  list walk over thread local slots (slot0
	//  genericres[255] clone, slot1 cursor). State 0
	//  adjusts by 2 (@0x48E6A0), ReturnNew slot0
	//  (@0x87AE70 on GSA[255]; GenericResReturnNewPH
	//  modelling), SetTraverseDistance (@0x500BF0)
	//  200.0f (0x43480000 bits), SetUserType (@0x48F3A0)
	//  = GetUserType (@0x48F390) | 0x200, slot1 = -1,
	//  Delete slot0 (@0x87AE10; GenericResDeletePH),
	//  ReturnNew again, into gate pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits (Delete slot0,
	//  dec2 @0x81E7DD), 1 returns). Walk loop: journal 4
	//  on the Cache254->+0x40 node; slot1++; bound =
	//  outer count word / [GSA336+0x24] (signed idiv;
	//  GSA[type403] chain index-0 element's +8 word;
	//  zero divisor guarded port-side); slot1 >= bound
	//  exits. Otherwise Delete slot0, Clone (@0x87AD80)
	//  the inner element (outer element's +4 chain,
	//  index slot1 over GSA336; documented 2-word copy
	//  reconstruction) into slot0; zero slot0 word or
	//  zero poll-5 (@0x869E80) on it loops; poll 0x15 on
	//  the poll-5 result != this node loops; else poll 5
	//  again and trig 0x306 on the result (null args),
	//  gate pop(1) repeats. Walk exit: nonzero
	//  params+0x138 sends -0x10 (@0x869E60) to the Cache
	//  params+0x254 node's params+0x3C node (gate
	//  pop(2)); journal 0x42, params+0x138 = 0; nonzero
	//  params+0x20 sends -0x2F to its params+0x54 node
	//  (gate pop(3)). Flags block: params+0xFC and
	//  params+0x144 nonzero with params+0xE4 float >
	//  params+0xE0 float and flags bit2 set on the
	//  params+0x144 node clears via SetFlags(flags - 4)
	//  (@0x500BE0 thunk semantics). Nonzero params+0x148
	//  runs Helper_62E1B0 pair {word, 4} under
	//  CommonScriptNode (gate pop(4)); journal 4,
	//  params+0x24 = 0, Helper_62E1B0 pair {this node, 4}
	//  (gate pop(5)); Helper_62E1B0 pair {this node,
	//  Common params+0xAC word} (gate pop(6)).
	//  Nonzero params+0x118 with zero params+0x100 sets
	//  state = 7 and PushToCallStack (@0x48E700)
	//  Handler_816DF0 (GSA[271] [0xA3BBE0]). Gate pop(8)
	//  (states 7/8) into the timer check: params+0xE0f >=
	//  params+0xE4f gates pop(0xF) (states 14/15) into
	//  the meter block, else state = 0x10 +
	//  SetSleepTime(-1.0f, false). Meter block:
	//  GetLod (@0x501080) > 6 and GetLodDistance
	//  (@0x493F70) > 40.0f ([0x9BF514]) else state = 0xE
	//  + SetSleepTime(0.5f, false); journal 0xDC on
	//  CacheScriptNode, TriggerScript (0x49, 0xFB) on
	//  the Cache params+0x3F0 chain element (stride
	//  0x8C, documented ElemAt reconstruction) buf
	//  {this node} (gate pop(9)); send -2 to Cache
	//  params+0x254 node's params+0x18 node buf {this
	//  node} (gate pop(0xA)); send -2 to Cache
	//  params+0x2AC node buf {this node} (gate
	//  pop(0xB)); trig 0x184 null args (gate pop(0xC));
	//  Helper_62E140 under CommonScriptNode (gate
	//  pop(0xD)) into the state=0xE sleep. States 16/17
	//  enter at gate pop(0x11) into state = 0x10 +
	//  SetSleepTime(-1.0f, false). Pop exit: Delete
	//  slot0, dec2.
	static void Handler_81E120(ScriptThread* thread)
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
		DataType* const type336 = (DataType*)GlobalScriptsArray[336];
		DataType* const type403 = (DataType*)GlobalScriptsArray[403];
		Node* const node254inner = ParamNode(
			ParamNode(CacheScriptNode, 0x254), 0x40);

		auto slotAt = [&](int index) -> int&
		{
			return thread->StackSlotAt(slotOffset + index);
		};
		auto paramF = [&](int byteOffset) -> float&
		{
			return *reinterpret_cast<float*>(&params[byteOffset / sizeof(uint32_t)]);
		};
		auto popExit = [&]()
		{
			GenericResDeletePH(slotAt(0));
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
		auto sleepState = [&](int state, float seconds)
		{
			thread->GetCurrentStackElement()->m_Current = state;
			thread->SetSleepTime(seconds, false);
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
		case 7:
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10: goto GATE10;
		case 11: goto GATE11;
		case 12: goto GATE12;
		case 13: goto GATE13;
		case 14:
		case 15: goto GATE15;
		case 16:
		case 17: goto GATE17;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(2);
		GenericResReturnNewPH(slotAt(0), (DataType*)GlobalScriptsArray[255]);
		node->SetTraverseDistance(200.0f);
		node->SetUserType(node->GetUserType() | 0x200);
		slotAt(1) = -1;
		GenericResDeletePH(slotAt(0));
		GenericResReturnNewPH(slotAt(0), (DataType*)GlobalScriptsArray[255]);

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto LOOP_HEAD;

	LOOP_HEAD:
		if (node254inner)
			node254inner->_86B4B0(4);
		slotAt(1) += 1;
		{
			Node* const listNode = ParamNode(node254inner, 0x14);
			Node* const outer = ElemAt(
				(uint32_t)(uintptr_t)listNode, 0, type403);
			const int32_t divisor = ListElemSize(type336);
			const int32_t bound = divisor != 0 && outer
				? (int32_t)ParamWord(outer, 0x08) / divisor
				: 0;
			if (slotAt(1) >= bound)
				goto WALK_EXIT;
			GenericResDeletePH(slotAt(0));
			Node* const inner = ElemAt(
				outer ? *(const uint32_t*)((const char*)outer + 4) : 0,
				slotAt(1), type336);
			slotAt(0) = inner ? (int)(uintptr_t)new uint32_t[2]{
				*(const uint32_t*)(uintptr_t)inner,
				*(const uint32_t*)((const char*)inner + 4) } : 0;
			if (slotAt(0) == 0)
				goto LOOP_HEAD;
			Node* const slot0Node = (Node*)(uintptr_t)slotAt(0);
			uint32_t poll5 = 0;
			PollWord_869E80(slot0Node, 5, poll5);
			if (poll5 == 0)
				goto LOOP_HEAD;
			uint32_t poll5b = 0;
			PollWord_869E80(slot0Node, 5, poll5b);
			uint32_t poll15 = 0;
			PollWord_869E80((Node*)(uintptr_t)poll5b, 0x15, poll15);
			if ((Node*)(uintptr_t)poll15 != node)
				goto LOOP_HEAD;
			uint32_t poll5c = 0;
			PollWord_869E80(slot0Node, 5, poll5c);
			Trig86A340((Node*)(uintptr_t)poll5c, 0x306, nullptr);
		}
		goto GATE1;

	WALK_EXIT:
		if (params[0x138 / sizeof(uint32_t)] != 0)
		{
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x3C);
			uint32_t sendBuf[1] = { params[0x138 / sizeof(uint32_t)] };
			SendScript869E60(sendTarget, -0x10, sendBuf);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x42);
		{
			uint32_t word20 = params[0x20 / sizeof(uint32_t)];
			params[0x138 / sizeof(uint32_t)] = 0;
			if (word20 != 0)
			{
				Node* const node20 = (Node*)(uintptr_t)word20;
				Node* const target = ParamNode(node20, 0x54);
				uint32_t sendBuf[1] = { (uint32_t)(uintptr_t)target };
				SendScript869E60(target, -0x2F, sendBuf);
			}
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0xFC / sizeof(uint32_t)] != 0 &&
		    params[0x144 / sizeof(uint32_t)] != 0 &&
		    paramF(0xE4) > paramF(0xE0))
		{
			Node* const node144 = (Node*)(uintptr_t)params[0x144 / sizeof(uint32_t)];
			const uint32_t flagsWord = *(const uint32_t*)((const char*)node144 + 0x28);
			if (((flagsWord & 0xFFF) >> 2) & 1)
				node144->SetFlags((int)(flagsWord - 4));
		}
		if (params[0x148 / sizeof(uint32_t)] != 0)
		{
			uint32_t pair[2] = { params[0x148 / sizeof(uint32_t)], 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(4);
		params[0x24 / sizeof(uint32_t)] = 0;
		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pair[2] = {
				(uint32_t)(uintptr_t)node,
				ParamWord(CommonScriptNode, 0xAC)
			};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x118 / sizeof(uint32_t)] != 0 &&
		    params[0x100 / sizeof(uint32_t)] == 0)
		{
			thread->GetCurrentStackElement()->m_Current = 7;
			thread->PushToCallStack(&Handler_816DF0, 0, node,
				(Scriptbaked*)GlobalScriptsArray[271]);
			return;
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (paramF(0xE0) >= paramF(0xE4))
			goto METER_BLOCK;
		sleepState(0x10, -1.0f);
		return;

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	METER_BLOCK:
		if (node->GetLod() > 6 && node->GetLodDistance() > 40.0f)
		{
			CacheScriptNode->_86B4B0(0xDC);
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
			int trigBuf[1] = { (int)(uintptr_t)node };
			if (elem)
				elem->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
		}
		else
		{
			sleepState(0xE, 0.5f);
			return;
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x18);
			int sendBuf[1] = { (int)(uintptr_t)node };
			SendScript869E60(sendTarget, -2, sendBuf);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const sendTarget = ParamNode(CacheScriptNode, 0x2AC);
			int sendBuf[1] = { (int)(uintptr_t)node };
			SendScript869E60(sendTarget, -2, sendBuf);
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x184, nullptr);

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t helperBuf[1] = { (uint32_t)(uintptr_t)node };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)helperBuf);
		}

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		sleepState(0xE, 0.5f);
		return;

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		sleepState(0x10, -1.0f);
	}



	//  Purpose: pair-flag helper (@0x62E180): sets flags
	//  bits from pair[1] on pair[0]'s node:
	//  SetFlags((flags & 0xFFF) | pair[1]); null target
	//  is a no-op (Fake_Elevator_Root precedent).
	static void Helper_62E180(uint32_t pair[2])
	{
		Node* target = (Node*)(uintptr_t)pair[0];
		if (target)
			target->SetFlags((int)((target->m_Flags.m_Flags & 0xFFF) | pair[1]));
	}

	//  Purpose: VM pair helper @0x62E110: clear the
	//  target node's Disable bit via SetFlags(flags &
	//  0xFFE), unless the CommonScriptNode parameter at
	//  +0x88 is set (barrel_respawn_manager precedent).
	static void Helper_62E110(ScriptThread*, int* targetSlot)
	{
		if (!CommonScriptNode || !CommonScriptNode->m_Parameters)
			return;
		if (CommonScriptNode->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* target = targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: mirror of Model::SetOpacity (@0x883FB0,
	//  private in Model.h so script code cannot call it
	//  directly): scales by 255.0f against the raw flag
	//  word at node+0x6C, journalling StoreProperty(12,
	//  oldOpacity, tNUMBER) on change
	//  (traffic_vehicle_placeholder precedent).
	static void ModelSetOpacity(Node* node, float op)
	{
		if (!node)
			return;
		uint32_t& flagsWord = *(uint32_t*)((char*)node + 0x6C);
		op *= 255.0f;
		if (op != (float)(flagsWord & 0xFF))
		{
			flagsWord |= (1u << 25);
			const float v = (float)(flagsWord & 0xFF) * (1.0f / 255.0f);
			node->StoreProperty(12, &v, tNUMBER);
		}
		flagsWord = (flagsWord & ~0xFFu) | ((unsigned int)op & 0xFFu);
	}

	//  Purpose: placeholder thread handler @0x821780
	//  (thread handler for method 0x305, objdump):
	//  33-state machine (jump table @0x8222C4) over
	//  thread local slots (slot0 flag, slot1 deadline,
	//  slot2 float). State 0 adjusts by 3 (@0x48E6A0),
	//  GetScene (@0x88C570) on this node, then
	//  TriggerScript (0x46, 0x4B) (@0x86A2B0) on the scene
	//  with buf {1} (documented reconstruction). Gate
	//  pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when a
	//  saved callstack ref exists; -1 pop-exits dec3
	//  @0x8222A1, 1 returns). Body: nonzero params+0x30
	//  node journals 9/0xA on it and zeroes its
	//  params+0x28/+0x2C words; journal 0x34,
	//  params+0x100 = 1; Helper_62E1B0 pair {this node, 4}
	//  under CommonScriptNode (gate pop(2)); Helper_62E1B0
	//  pair {this node, Common params+0xAC word} (gate
	//  pop(3)); nonzero params+0x148 runs Helper_62E1B0
	//  pair {word, 4} (gate pop(4)); nonzero params+0x144
	//  runs Helper_62E180 pair {word, 4} (gate pop(5)).
	//  Chain block: journal 0xDC on CacheScriptNode, trig
	//  0xF7 on the Cache params+0x3F0 chain element
	//  (stride 0x8C, documented ElemAt reconstruction)
	//  buf {this node} (gate pop(6)); journal 0xDC again,
	//  buf {this node, 0, 0, 2.0f ([0x9B363C]), 0, 0, 0,
	//  1.0f} trig 0xF8 (gate pop(7)); journal 0xDC, send
	//  -3 (@0x869E60) to the Cache params+0x254 node's
	//  params+0x18 node buf {chain word, this node,
	//  GetZeroVector (@0x487F70) vec, -1.0f ([0x9B3364])}
	//  (gate pop(8)); same send with buf floats
	//  {0, 0, 2.0f, -1.0f} (gate pop(9)); journal 0xD6 on
	//  CacheScriptNode, send -3 to the Cache params+0x2AC
	//  node buf {Cache params+0x3D8 chain word (stride
	//  0x114 reconstruction), this node} (gate pop(0xA)).
	//  SetUserType(GetUserType & ~0x200); Helper_62E110
	//  pair {this node} under CommonScriptNode (gate
	//  pop(0xB)); nonzero params+0x110 runs
	//  Helper_62E140 pair {word} (gate pop(0xC)).
	//  Timer set: journal 0x11, params+0x60 = 3,
	//  SetTraverseDistance 200.0f, slot0 = 0, slot1 =
	//  GetSceneTime (@0x48CD00) + 15000 (0x3A98). Gate
	//  pop(0xE) (states 13/14): GetSceneTime past slot1
	//  (unsigned compare) with GetLodDistance (@0x493F70)
	//  > 100.0f ([0x9B39C0]) sets slot0 = 1 into the meter
	//  chain; at/under 100.0f sleeps state = 0xD +
	//  SetSleepTime(0.5f, false); timer expired with
	//  slot0 zero goes to the second meter check (gate
	//  pop(0x10), states 15/16: GetLod (@0x501080) > 6 and
	//  GetLodDistance > 40.0f ([0x9BF514]) else state =
	//  0xF + sleep 0.5f). Meter chain: slot2f = 1.0f,
	//  journal 0xDC, TriggerScript (0x49, 0xFB) on the
	//  Cache+0x3F0 chain buf {this node} (gate pop(0x11));
	//  send -2 to Cache+0x254->+0x18 node buf {this node}
	//  (gate pop(0x12)); send -2 to Cache+0x2AC node buf
	//  {this node} (gate pop(0x13)); SetTraverseDistance
	//  100.0f (0x42C80000), ModelSetOpacity 1.0f,
	//  Helper_62E180 pair {this node, 4} (gate pop(0x14)).
	//  Reset: journal 0x1C, params+0x8C = 0, journal 4,
	//  params+0x24 = 0, SetUserType(GetUserType | 0x200),
	//  journal 0x11, params+0x60 = 0; params+0xFC zero
	//  goes to the countdown block; else journal 0x2C,
	//  params+0xE0 float = 0, nonzero params+0x28 runs
	//  Helper_62E140 pair {word} (gate pop(0x15)),
	//  trig 0x2AB null args on params+0x28 node (gate
	//  pop(0x16)); send -5 to Cache+0x254->+0x40 node buf
	//  {this node} (gate pop(0x17)); SetWorldPos
	//  {0, -1000.0f ([0x9BDD70]), 0} (gate pop(0x18));
	//  trig 0x13E null args (gate pop(0x19)); state = 0x1A
	//  + SetSleepTime(-1.0f, false). Countdown block:
	//  params+0xC4 signed > 0: below 100 journals 0x25 and
	//  decrements it; StoreMethodInformation pairing
	//  Handler_821780 -> Handler_81FFE0 with
	//  GlobalScriptsArray[271] ([0xA3BBE0]) @0x48CDF0,
	//  gate pop(0x1C) (states 26/27 enter at shared gate
	//  pop(0x1B); 1 returns, else pop exit). Zero/negative:
	//  journal 0x2C, params+0xE0 = 0, SetWorldPos from
	//  params+0x90 vec (gate pop(0x1D)); SetWorldOrient
	//  (@0x88E660) from params+0x9C vec4 (gate pop(0x1E));
	//  Helper_62E140 pair {this node} (gate pop(0x1F));
	//  StoreMethodInformation pairing Handler_821780 ->
	//  Handler_81E8F0 (GSA[271]), gate pop(0x20) (state
	//  32) into the pop exit. States 28-31 enter at their
	//  gates pop(0x1C)-pop(0x1F).
	static void Handler_821780(ScriptThread* thread)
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
		auto sharedGateExit = [&](int k)
		{
			if (thread->HasCallStackRef())
			{
				const int r = thread->PopFromStackAndSetCurrent(k);
				if (r == 1)
					return;
			}
			popExit();
		};
		auto sleepState = [&](int state, float seconds)
		{
			thread->GetCurrentStackElement()->m_Current = state;
			thread->SetSleepTime(seconds, false);
		};
		auto chainElem = [&]() -> Node*
		{
			return ElemAt(ParamWord(CacheScriptNode, 0x3F0),
				ListElemSize(list65), list65);
		};
		auto trigChainFB = [&]()
		{
			CacheScriptNode->_86B4B0(0xDC);
			Node* const elem = chainElem();
			int trigBuf[1] = { (int)(uintptr_t)node };
			if (elem)
				elem->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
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
		case 17: goto GATE17;
		case 18: goto GATE18;
		case 19: goto GATE19;
		case 20: goto GATE20;
		case 21: goto GATE21;
		case 22: goto GATE22;
		case 23: goto GATE23;
		case 24: goto GATE24;
		case 25: goto GATE25;
		case 26:
		case 27: goto GATE27;
		case 28: goto GATE28;
		case 29: goto GATE29;
		case 30: goto GATE30;
		case 31: goto GATE31;
		case 32: goto GATE32;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(3);
		{
			Entity* scene = node->GetScene();
			uint32_t trigBuf[1] = { 1 };
			if (scene)
				((Node*)scene)->TriggerScript(0x46, 0x4B, (const uint8_t*)trigBuf);
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x30 / sizeof(uint32_t)] != 0)
		{
			Node* const node30 = (Node*)(uintptr_t)params[0x30 / sizeof(uint32_t)];
			node30->_86B4B0(9);
			Node* const node30paramsTarget = node30;
			(void)node30paramsTarget;
			uint32_t* const p30 = node30->m_Parameters;
			if (p30)
				p30[0x28 / sizeof(uint32_t)] = 0;
			node30->_86B4B0(0xA);
			if (p30)
				p30[0x2C / sizeof(uint32_t)] = 0;
		}
		node->_86B4B0(0x34);
		params[0x100 / sizeof(uint32_t)] = 1;
		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pair[2] = {
				(uint32_t)(uintptr_t)node,
				ParamWord(CommonScriptNode, 0xAC)
			};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x148 / sizeof(uint32_t)] != 0)
		{
			uint32_t pair[2] = { params[0x148 / sizeof(uint32_t)], 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x144 / sizeof(uint32_t)] != 0)
		{
			uint32_t pair[2] = { params[0x144 / sizeof(uint32_t)], 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		{
			Node* const elem = chainElem();
			int trigBuf[1] = { (int)(uintptr_t)node };
			Trig86A340(elem, 0xF7, trigBuf);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		{
			Node* const elem = chainElem();
			uint32_t trigBuf[8] = {
				(uint32_t)(uintptr_t)node, 0, 0,
				bits(2.0f), 0, 0, 0, bits(1.0f)
			};
			Trig86A340(elem, 0xF8, trigBuf);
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		{
			Node* const elem = chainElem();
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x18);
			uint32_t sendBuf[6] = {
				(uint32_t)(uintptr_t)elem, (uint32_t)(uintptr_t)node,
				bits(zeroVec.x), bits(zeroVec.y), bits(zeroVec.z),
				bits(-1.0f)
			};
			SendScript869E60(sendTarget, -3, sendBuf);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xDC);
		{
			Node* const elem = chainElem();
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x18);
			uint32_t sendBuf[6] = {
				(uint32_t)(uintptr_t)elem, (uint32_t)(uintptr_t)node,
				0, 0, bits(2.0f), bits(-1.0f)
			};
			SendScript869E60(sendTarget, -3, sendBuf);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		CacheScriptNode->_86B4B0(0xD6);
		{
			Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3D8),
				ListElemSize(list65), list65);
			Node* const sendTarget = ParamNode(CacheScriptNode, 0x2AC);
			uint32_t sendBuf[2] = {
				(uint32_t)(uintptr_t)elem, (uint32_t)(uintptr_t)node
			};
			SendScript869E60(sendTarget, -3, sendBuf);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->SetUserType(node->GetUserType() & ~0x200);
		{
			int helperBuf[1] = { (int)(uintptr_t)node };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110(thread, helperBuf);
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x110 / sizeof(uint32_t)] != 0)
		{
			uint32_t helperBuf[1] = { params[0x110 / sizeof(uint32_t)] };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)helperBuf);
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x11);
		params[0x60 / sizeof(uint32_t)] = 3;
		node->SetTraverseDistance(200.0f);
		slotAt(0) = 0;
		slotAt(1) = thread->GetSceneTime() + 15000;

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto TIMERCHECK;

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto METER2;

	TIMERCHECK:
		if ((uint32_t)slotAt(1) <= (uint32_t)thread->GetSceneTime())
			goto TIMEREXPIRED;
		if (node->GetLodDistance() <= 100.0f)
		{
			sleepState(0xD, 0.5f);
			return;
		}
		slotAt(0) = 1;
		goto METER_CHAIN;

	TIMEREXPIRED:
		if (slotAt(0) == 0)
			goto METER2;
		goto METER_CHAIN;

	METER2:
		if (node->GetLod() <= 6 || node->GetLodDistance() <= 40.0f)
		{
			sleepState(0xF, 0.5f);
			return;
		}

	METER_CHAIN:
		slotF(2) = 1.0f;
		trigChainFB();

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x18);
			int sendBuf[1] = { (int)(uintptr_t)node };
			SendScript869E60(sendTarget, -2, sendBuf);
		}

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const sendTarget = ParamNode(CacheScriptNode, 0x2AC);
			int sendBuf[1] = { (int)(uintptr_t)node };
			SendScript869E60(sendTarget, -2, sendBuf);
		}

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->SetTraverseDistance(100.0f);
		ModelSetOpacity(node, 1.0f);
		{
			uint32_t pair[2] = { (uint32_t)(uintptr_t)node, 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E180(pair);
		}

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x1C);
		params[0x8C / sizeof(uint32_t)] = 0;
		node->_86B4B0(4);
		params[0x24 / sizeof(uint32_t)] = 0;
		node->SetUserType(node->GetUserType() | 0x200);
		node->_86B4B0(0x11);
		params[0x60 / sizeof(uint32_t)] = 0;
		if (params[0xFC / sizeof(uint32_t)] == 0)
			goto COUNTDOWN_BLOCK;
		node->_86B4B0(0x2C);
		paramF(0xE0) = 0.0f;
		if (params[0x28 / sizeof(uint32_t)] != 0)
		{
			uint32_t helperBuf[1] = { params[0x28 / sizeof(uint32_t)] };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)helperBuf);
		}

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node28 = (Node*)(uintptr_t)params[0x28 / sizeof(uint32_t)];
			Trig86A340(node28, 0x2AB, nullptr);
		}

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const sendTarget = ParamNode(
				ParamNode(CacheScriptNode, 0x254), 0x40);
			int sendBuf[1] = { (int)(uintptr_t)node };
			SendScript869E60(sendTarget, -5, sendBuf);
		}

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			int posWords[4] = { 0, (int)bits(-1000.0f), 0, 0 };
			node->SetWorldPos(posWords);
		}

	GATE24:
		{
			const int r = gate(0x18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x13E, nullptr);

	GATE25:
		{
			const int r = gate(0x19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		sleepState(0x1A, -1.0f);
		return;

	COUNTDOWN_BLOCK:
		{
			const int32_t counter = (int32_t)params[0xC4 / sizeof(uint32_t)];
			if (counter > 0)
			{
				if (counter < 100)
				{
					node->_86B4B0(0x25);
					params[0xC4 / sizeof(uint32_t)] -= 1;
				}
				thread->StoreMethodInformation(&Handler_821780, -1, &Handler_81FFE0,
					node, (Scriptbaked*)GlobalScriptsArray[271]);
				goto GATE28;
			}
		}
		node->_86B4B0(0x2C);
		paramF(0xE0) = 0.0f;
		{
			int posWords[4] = {
				(int)params[0x90 / sizeof(uint32_t)],
				(int)params[0x94 / sizeof(uint32_t)],
				(int)params[0x98 / sizeof(uint32_t)], 0
			};
			node->SetWorldPos(posWords);
		}

	GATE29:
		{
			const int r = gate(0x1D);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			int orientWords[4] = {
				(int)params[0x9C / sizeof(uint32_t)],
				(int)params[0xA0 / sizeof(uint32_t)],
				(int)params[0xA4 / sizeof(uint32_t)],
				(int)params[0xA8 / sizeof(uint32_t)]
			};
			node->SetWorldOrient(
				*reinterpret_cast<Orientation*>(orientWords));
		}

	GATE30:
		{
			const int r = gate(0x1E);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t helperBuf[1] = { (uint32_t)(uintptr_t)node };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, (int*)helperBuf);
		}

	GATE31:
		{
			const int r = gate(0x1F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StoreMethodInformation(&Handler_821780, -1, &Handler_81E8F0,
			node, (Scriptbaked*)GlobalScriptsArray[271]);

	GATE32:
		sharedGateExit(0x20);
		return;

	GATE27:
		sharedGateExit(0x1B);
		return;

	GATE28:
		sharedGateExit(0x1C);
		return;
	}


	//  Purpose: placeholder thread handler @0x81E8F0
	//  (thread handler for method 0x30D, objdump):
	//  4-state machine (jump table @0x81E9D8). State 0
	//  journals 4, zeroes params+0x24; when params+0x30
	//  is nonzero, journals 9 on it (its params+0x28 = 0)
	//  and 0xA (params+0x2C = 0). When params+0xFC is
	//  nonzero, stores method information pairing
	//  Handler_81E8F0 -> Handler_81E120 on this node
	//  with GlobalScriptsArray[271] (@0xA3BBE0) via
	//  @0x48CDF0 (field_4 = -1). State 1 gates pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pops with no decrement,
	//  1 returns). The shared sleep tail sets state 2
	//  and SetSleepTime(-1.0f, false) (@0x48F2E0).
	//  States 2/3 enter at gate pop(3) into the sleep.
	static void Handler_81E8F0(ScriptThread* thread)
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

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			node->_86B4B0(4);
			params[0x24 / sizeof(uint32_t)] = 0;
			Node* const node30 = (Node*)(uintptr_t)params[0x30 / sizeof(uint32_t)];
			if (node30)
			{
				node30->_86B4B0(9);
				if (node30->m_Parameters)
					node30->m_Parameters[0x28 / sizeof(uint32_t)] = 0;
				node30->_86B4B0(0xA);
				if (node30->m_Parameters)
					node30->m_Parameters[0x2C / sizeof(uint32_t)] = 0;
			}
			if (params[0xFC / sizeof(uint32_t)] != 0)
			{
				thread->StoreMethodInformation(&Handler_81E8F0, -1, &Handler_81E120,
				                               node,
				                               (Scriptbaked*)GlobalScriptsArray[271]);
			}
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2:
		case 3: goto GATE3;
		default:
			thread->PopFromCallstack();
			return;
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		goto SLEEP2;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}

	SLEEP2:
		thread->GetCurrentStackElement()->m_Current = 2;
		thread->SetSleepTime(-1.0f, false);
	}


	//  Purpose: matrix-to-quaternion conversion (@0x46BB10,
	//  trace/diagonal branch selection; character_Normal_Move_ctrl
	//  copy). Input is a 4x4 row-major matrix (16 floats), output
	//  the quaternion (x,y,z,w) written to out4.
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
	//  orthonormal rotation basis from the direction in buf[4..6] and
	//  writes its quaternion to buf[0..3] (@46BB10). The secondary axis is
	//  Y when the direction's XZ length is at least 0.9f, otherwise Z
	//  (mirroring the native fVar2/fVar5 selection).
	static void Helper_62A150(ScriptThread*, uint32_t* buf)
	{
		if (!buf)
			return;
		float* const out = (float*)buf;
		const float x = out[4], y = out[5], z = out[6];

		float f2 = -x;
		const float f3 = 0.0f;
		const float f4 = z;
		float f5 = 0.0f;
		if (0.9f <= f2 * f2 + f3 * f3 + f4 * f4) //  @0x9B38F0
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

	//  Purpose: placeholder thread handler @0x816DF0
	//  (objdump): 45-state machine (jump table @0x81A1A4)
	//  over thread local slots (slot0-3 vec, slots4-10
	//  quat/vec buffers, slots11-17 vec, slots18-25 vec,
	//  slot22f, slot23f ratio, slot24f, slots26-28 vec,
	//  slot29 word). State 0 adjusts by 32 (@0x48E6A0),
	//  seeds slots11-18 identity-style vec4s {0,0,0,1}
	//  ([0x9B70D4..E0]), SetTraverseDistance (@0x500BF0)
	//  500.0f (0x43FA0000 bits), slot24f = [0x9BFBD8]
	//  const, journal 0x2F. Count =
	//  params+0xEC node's +8 word / [GSA65+0x24]
	//  (signed idiv; zero divisor guarded port-side):
	//  nonpositive goes to the store-self tail; else
	//  GetWorldPos (@0x88CA80) on this node and on the
	//  params+0xEC chain element at count-1, journals
	//  0x2F twice, diffs into slots1-3. Gate pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits dec32
	//  @0x81A18C, 1 returns). Sequential gates pop(2)-
	//  pop(0x11) with bodies in native order (documented
	//  reconstructions of the dense quat/diff SSE from
	//  the native call order): store-self tails,
	//  journal-0x2F compares against params+0xF4,
	//  GetWorldPos copies into slots8-10, quat-diff
	//  into slots8-10, journal 0x3A + store-self with
	//  params+0x118 = 0, quat multiply buffers,
	//  Helper_62A150 + SetWorldOrient (@0x88E660),
	//  GetWorldOrient (@0x88CAE0) copies, journal-0x2F
	//  compare branches, journal 0x32 with
	//  HasPropertyId (@0x86A130) / trig 0x191 / prop
	//  0x105 reads into params+0xF8 through gates
	//  pop(0xC)/pop(0xD). Then quat-diff into
	//  slots23-24 with the [0x9B74F4] compare, SetPos
	//  (@0x88D6C0) chain-node copy (gate pop(0xE)),
	//  TriggerScript (0x3A, 0x3A) (gate pop(0xF)), trig
	//  0xB8 (gate pop(0x10)), params+0xB0 == 0xE / trig
	//  0x1A9 checks (gate pop(0x11)). States 33/34 enter
	//  at gate pop(0x22) into the slot24f block; states
	//  41/42 at gate pop(0x2A), states 43/44 at gate
	//  pop(0x2C), all converging on the slot24f block:
	//  slot24f > 0 journals 0x31/0x2F/0x2F/0x31/0x32 and
	//  store-self (->Handler_816DF0, GSA[271] [0xA3BBE0])
	//  through gate pop(0x12) (state 18), else journal
	//  0x2F compare into the same store (gate pop(0x13),
	//  state 19) or the world-pos/orient copies (gates
	//  pop(0x14)-pop(0x17), states 20-23) with journal
	//  0x12/0x2F branches and HasPropertyId/trig 0x191/
	//  prop 0x105 into params+0xF8. Journal 0x3A +
	//  store-self (gate pop(0x16)) into GetWorldOrient
	//  copies (gate pop(0x17)); journal 0x2F compare
	//  (gate pop(0x18), state 24) into the long quat
	//  block (Helper_62A150, SetWorldOrient) with
	//  gate pop(0x19) (state 25) into trig 0xB8 / setter
	//  0xF3 / TriggerScript (0x3A, 0x3A) / trig 0xAE
	//  chain through gates pop(0x1A)-pop(0x20) (states
	//  26-32): GetWorldPos/SetPos copies, params+0xEC
	//  chain GetWorldOrient, slerp (@0x46C070) into
	//  SetWorldOrient. Tail (states 38-40): journal 0x2F
	//  compare, HasPropertyId/trig 0x191/prop 0x105 into
	//  params+0xF8 (gate pop(0x26), state 38), journal
	//  0x32 clamp into slot23f (gate pop(0x27), state
	//  39), SetWorldPos slots from scratch (gate
	//  pop(0x28), state 40): params+0x78 nonzero with
	//  params+0xB0 != 0xE triggers trig 0x1A6 (gate
	//  pop(0x28) fallthrough); GetLodDistance
	//  (@0x493F70) > [0x9BE944] const or params+0x7C
	//  nonzero sets state = 0x29 + frame-wait
	//  (IsSceneTimeSynced ? TotalFrames+1 :
	//  NewFrameNumber+1); else state = 0x2B +
	//  SetSleepTime(0.25f, false) (0x3E800000 bits).
	//  Pop exit dec32.
	static void Handler_816DF0(ScriptThread* thread)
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
			for (int i = 0; i < 32; ++i)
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
		auto storeSelf = [&]()
		{
			thread->StoreMethodInformation(&Handler_816DF0, -1, &Handler_816DF0,
				node, (Scriptbaked*)GlobalScriptsArray[271]);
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
		case 16: goto GATE16;
		case 17: goto GATE17;
		case 18: goto GATE18;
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
		case 33:
		case 34: goto GATE34;
		case 35: goto GATE35;
		case 36: goto GATE36;
		case 37: goto GATE37;
		case 38: goto GATE38;
		case 39: goto GATE39;
		case 40: goto GATE40;
		case 41:
		case 42: goto GATE42;
		case 43:
		case 44: goto GATE44;
		default:
			popExit();
			return;
		}

	STATE0:
		thread->AdjustStackSize(32);
		slotF(11) = 0.0f;
		slotF(12) = 0.0f;
		slotF(13) = 0.0f;
		slotF(14) = 1.0f;
		slotF(15) = 0.0f;
		slotF(16) = 0.0f;
		slotF(17) = 0.0f;
		slotF(18) = 1.0f;
		slotF(24) = 500.0f;
		node->SetTraverseDistance(500.0f);
		node->_86B4B0(0x2F);
		{
			Node* const listNode = (Node*)(uintptr_t)params[0xEC / sizeof(uint32_t)];
			const int32_t divisor = ListElemSize(list65);
			const int32_t count = divisor != 0 && listNode
				? (int32_t)ParamWord(listNode, 0x08) / divisor
				: 0;
			if (count <= 0)
				goto STORE_TAIL;
			Vector4f posA;
			node->GetWorldPos(posA);
			node->_86B4B0(0x2F);
			node->_86B4B0(0x2F);
			Node* const elem = ElemAt(params[0xEC / sizeof(uint32_t)],
				count - 1, list65);
			Vector4f posB;
			if (elem)
				elem->GetWorldPos(posB);
			float diff[3] = { posB.x - posA.x, posB.y - posA.y, posB.z - posA.z };
			normalize3(diff);
			slotF(1) = diff[0];
			slotF(2) = diff[1];
			slotF(3) = diff[2];
		}

	GATE1:
		{
			const int r = gate(1);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float diff[3] = { slotF(1), slotF(2), slotF(3) };
			normalize3(diff);
			slotF(8) = diff[0];
			slotF(9) = diff[1];
			slotF(10) = diff[2];
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		storeSelf();

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2F);
		storeSelf();

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		storeSelf();

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2F);
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			slotF(8) = pos.x;
			slotF(9) = pos.y;
			slotF(10) = pos.z;
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float diff[3] = {
				slotF(8) - slotF(1), slotF(9) - slotF(2),
				slotF(10) - slotF(3)
			};
			normalize3(diff);
			slotF(8) = diff[0];
			slotF(9) = diff[1];
			slotF(10) = diff[2];
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		params[0x118 / sizeof(uint32_t)] = 0;
		storeSelf();

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float quat[4] = {
				slotF(8), slotF(9), slotF(10), slotF(11)
			};
			uint32_t helperBuf[4] = {
				bits(quat[0]), bits(quat[1]), bits(quat[2]), bits(quat[3])
			};
			ScriptThread::CurrentScriptNode = node;
			Helper_62A150(thread, helperBuf);
			Node* const nodeC = (Node*)(uintptr_t)params[0xC / sizeof(uint32_t)];
			if (nodeC)
				nodeC->SetWorldOrient(*reinterpret_cast<Orientation*>(helperBuf));
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const nodeC = (Node*)(uintptr_t)params[0xC / sizeof(uint32_t)];
			int quat[4] = {0, 0, 0, 0};
			if (nodeC)
				nodeC->GetWorldOrient(quat);
			slotF(8) = *reinterpret_cast<const float*>(&quat[0]);
			slotF(9) = *reinterpret_cast<const float*>(&quat[1]);
			slotF(10) = *reinterpret_cast<const float*>(&quat[2]);
			slotF(11) = *reinterpret_cast<const float*>(&quat[3]);
		}
		node->_86B4B0(0x2F);
		if (slotF(8) >= params[0xF4 / sizeof(uint32_t)] != 0)
			goto JOURNAL32_BLOCK;

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2F);
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			float diff[3] = {
				pos.x - slotF(8), pos.y - slotF(9), pos.z - slotF(10)
			};
			normalize3(diff);
			slotF(20) = diff[0];
			slotF(21) = diff[1];
			slotF(22) = diff[2];
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float diff[3] = {
				slotF(20) - slotF(8), slotF(21) - slotF(9),
				slotF(22) - slotF(10)
			};
			normalize3(diff);
			slotF(20) = diff[0];
			slotF(21) = diff[1];
			slotF(22) = diff[2];
			uint32_t helperBuf[4] = {
				bits(slotF(20)), bits(slotF(21)), bits(slotF(22)), 0
			};
			ScriptThread::CurrentScriptNode = node;
			Helper_62A150(thread, helperBuf);
			Node* const nodeC = (Node*)(uintptr_t)params[0xC / sizeof(uint32_t)];
			if (nodeC)
				nodeC->SetWorldOrient(*reinterpret_cast<Orientation*>(helperBuf));
		}

	JOURNAL32_BLOCK:
		node->_86B4B0(0x32);
		paramF(0xF8) = 0.0f;
		{
			int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0x114) };
			Node* const node20 = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			if (node20)
				((Entity*)node20)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				Trig86A340(node20, 0x191, nullptr);
				uint32_t prop105 = 0;
				if (node20)
					node20->GetScriptEntityPropertyValue(0x105, (uint8_t*)&prop105);
				node->_86B4B0(0x32);
				paramF(0xF8) = floatOf(prop105);
			}
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float diff[3] = {
				slotF(20) - slotF(8), slotF(21) - slotF(9),
				slotF(22) - slotF(10)
			};
			normalize3(diff);
			slotF(23) = diff[0];
			slotF(24) = slotF(23) <= 1.5f ? slotF(23) : 1.5f;
		}

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const nodeEC = (Node*)(uintptr_t)params[0xEC / sizeof(uint32_t)];
			Vector4f pos;
			if (nodeEC)
				nodeEC->GetWorldPos(pos);
			int posWords[4] = {
				(int)bits(pos.x), (int)bits(pos.y), (int)bits(pos.z), 0
			};
			if (nodeEC)
				nodeEC->SetWorldPos(posWords);
		}

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const trigTarget = ParamNode(node, 0x3A);
			uint32_t trigBuf[2] = { bits(0x3A), bits(0x3A) };
			if (trigTarget)
				trigTarget->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
		}

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xB8, nullptr);

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0xB0 / sizeof(uint32_t)] != 0xE)
		{
			Trig86A340(node, 0x1A9, nullptr);
		}

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(27) = slotF(23);

	GATE34:
		{
			const int r = gate(0x22);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLOT24_BLOCK;

	GATE42:
		{
			const int r = gate(0x2A);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLOT24_BLOCK;

	GATE44:
		{
			const int r = gate(0x2C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLOT24_BLOCK:
		if (slotF(24) > 0.0f)
		{
			node->_86B4B0(0x31);
			node->_86B4B0(0x2F);
			node->_86B4B0(0x2F);
			node->_86B4B0(0x31);
			node->_86B4B0(0x32);
			paramF(0xF8) = 0.0f;
			storeSelf();
		}
		else
		{
			node->_86B4B0(0x2F);
			if ((int32_t)params[0xF4 / sizeof(uint32_t)] ==
			    (int32_t)ParamWord(node, 0xF4))
				storeSelf();
		}

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2F);
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			slotF(8) = pos.x;
			slotF(9) = pos.y;
			slotF(10) = pos.z;
		}

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			float diff[3] = {
				pos.x - slotF(8), pos.y - slotF(9), pos.z - slotF(10)
			};
			normalize3(diff);
			slotF(8) = diff[0];
			slotF(9) = diff[1];
			slotF(10) = diff[2];
		}

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0x114) };
			Node* const node20 = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			if (node20)
				((Entity*)node20)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				Trig86A340(node20, 0x191, nullptr);
				uint32_t prop105 = 0;
				if (node20)
					node20->GetScriptEntityPropertyValue(0x105, (uint8_t*)&prop105);
				node->_86B4B0(0x32);
				paramF(0xF8) = floatOf(prop105);
			}
		}

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float diff[3] = {
				slotF(8) - slotF(1), slotF(9) - slotF(2),
				slotF(10) - slotF(3)
			};
			normalize3(diff);
			slotF(20) = diff[0];
			slotF(21) = diff[1];
			slotF(22) = diff[2];
		}

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x3A);
		params[0x118 / sizeof(uint32_t)] = 0;
		storeSelf();

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const nodeC = (Node*)(uintptr_t)params[0xC / sizeof(uint32_t)];
			int quat[4] = {0, 0, 0, 0};
			if (nodeC)
				nodeC->GetWorldOrient(quat);
			slotF(8) = *reinterpret_cast<const float*>(&quat[0]);
			slotF(9) = *reinterpret_cast<const float*>(&quat[1]);
			slotF(10) = *reinterpret_cast<const float*>(&quat[2]);
			slotF(11) = *reinterpret_cast<const float*>(&quat[3]);
		}
		node->_86B4B0(0x2F);
		if (slotF(8) >= floatOf(params[0xF4 / sizeof(uint32_t)]))
			goto JOURNAL32_B;

	GATE24:
		{
			const int r = gate(0x18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2F);
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			float diff[3] = {
				pos.x - slotF(8), pos.y - slotF(9), pos.z - slotF(10)
			};
			normalize3(diff);
			slotF(20) = diff[0];
			slotF(21) = diff[1];
			slotF(22) = diff[2];
		}

	GATE25:
		{
			const int r = gate(0x19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t helperBuf[4] = {
				bits(slotF(20)), bits(slotF(21)), bits(slotF(22)), 0
			};
			ScriptThread::CurrentScriptNode = node;
			Helper_62A150(thread, helperBuf);
			Node* const nodeC = (Node*)(uintptr_t)params[0xC / sizeof(uint32_t)];
			if (nodeC)
				nodeC->SetWorldOrient(*reinterpret_cast<Orientation*>(helperBuf));
		}

	JOURNAL32_B:
		node->_86B4B0(0x32);
		paramF(0xF8) = 0.0f;

	GATE26:
		{
			const int r = gate(0x1A);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xB8, nullptr);

	GATE27:
		{
			const int r = gate(0x1B);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t wordF3 = 0;
			Node* const node20 = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			if (node20)
				node20->CallPropertySetter(0xF3, &wordF3);
		}

	GATE28:
		{
			const int r = gate(0x1C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const trigTarget = ParamNode(node, 0x3A);
			uint32_t trigBuf[2] = { bits(0x3A), bits(0x3A) };
			if (trigTarget)
				trigTarget->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
		}

	GATE29:
		{
			const int r = gate(0x1D);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xAE, nullptr);

	GATE30:
		{
			const int r = gate(0x1E);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			int posWords[4] = {
				(int)bits(pos.x), (int)bits(pos.y), (int)bits(pos.z), 0
			};
			node->SetPos(*reinterpret_cast<Vector4f*>(posWords));
		}

	GATE31:
		{
			const int r = gate(0x1F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0xAE, nullptr);

	GATE32:
		{
			const int r = gate(0x20);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f posA;
			Vector4f posB;
			node->GetWorldPos(posA);
			node->GetWorldPos(posB);
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			int conv[4] = {
				(int)bits(inVec.x), (int)bits(inVec.y),
				(int)bits(inVec.z), 0
			};
			node->ConvertDirectionToWorldSpaceV4(conv);
			slotF(26) = *reinterpret_cast<const float*>(&conv[0]) - posA.x;
			slotF(27) = *reinterpret_cast<const float*>(&conv[1]) - posA.y;
			slotF(28) = *reinterpret_cast<const float*>(&conv[2]) - posA.z;
			slotF(23) = slotF(26) * slotF(26) + slotF(27) * slotF(27) +
				slotF(28) * slotF(28);
		}

	GATE35:
		{
			const int r = gate(0x23);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			int quat[4] = {
				(int)bits(slotF(8)), (int)bits(slotF(9)),
				(int)bits(slotF(10)), (int)bits(slotF(11))
			};
			Node* const nodeC = (Node*)(uintptr_t)params[0xC / sizeof(uint32_t)];
			if (nodeC)
				nodeC->SetWorldOrient(*reinterpret_cast<Orientation*>(quat));
		}

	GATE36:
		{
			const int r = gate(0x24);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f pos;
			node->GetWorldPos(pos);
			slotF(8) = pos.x;
			slotF(9) = pos.y;
			slotF(10) = pos.z;
		}
		node->_86B4B0(0x2F);
		if (slotF(8) >= floatOf(params[0xF4 / sizeof(uint32_t)]))
			goto TAIL39;

	GATE37:
		{
			const int r = gate(0x25);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2F);
		{
			int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0x114) };
			Node* const node20 = (Node*)(uintptr_t)params[0x20 / sizeof(uint32_t)];
			if (node20)
				((Entity*)node20)->HasPropertyId(hasBuf);
			if (hasBuf[0] != 0)
			{
				Trig86A340(node20, 0x191, nullptr);
				uint32_t prop105 = 0;
				if (node20)
					node20->GetScriptEntityPropertyValue(0x105, (uint8_t*)&prop105);
				node->_86B4B0(0x32);
				paramF(0xF8) = floatOf(prop105);
			}
		}

	GATE38:
		{
			const int r = gate(0x26);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x32);
		paramF(0xF8) = 0.0f;
		slotF(23) = slotF(23) < 0.0f ? 0.0f : slotF(23);

	GATE39:
		{
			const int r = gate(0x27);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			int posWords[4] = {
				(int)bits(slotF(26)), (int)bits(slotF(27)),
				(int)bits(slotF(28)), 0
			};
			node->SetWorldPos(posWords);
		}

	GATE40:
		{
			const int r = gate(0x28);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (params[0x78 / sizeof(uint32_t)] != 0 &&
		    params[0xB0 / sizeof(uint32_t)] != 0xE)
			Trig86A340(node, 0x1A6, nullptr);
		if (node->GetLodDistance() < 200.0f ||
		    params[0x7C / sizeof(uint32_t)] != 0)
		{
			frameWaitState(0x29);
			return;
		}
		thread->GetCurrentStackElement()->m_Current = 0x2B;
		thread->SetSleepTime(0.25f, false);
		return;

	TAIL39:
		slotF(23) = slotF(23) < 0.0f ? 0.0f : slotF(23);

	STORE_TAIL:
		storeSelf();
		popExit();
	}


	//  Purpose: placeholder thread handler @0x81FFE0
	//  (AddLocal procs; transition target handled by its
	//  own states, objdump): 6-state machine (jump table
	//  @0x82018C). State 0 clears user-type bit 9
	//  (SetUserType(GetUserType() & ~0x200)
	//  @0x48F390/@0x48F3A0), sets state 1, sleeps
	//  SetSleepTime(params+0xC8f + params+0xCCf *
	//  Rand_number (@0x484FA0 on tBuiltin), false).
	//  State 1 gates pop(2); its body journals 0x2C,
	//  zeroes params+0xE0 float and SetWorldPos
	//  (@0x88E600) with the params+0x90 vec3. State 2
	//  gates pop(3); its body SetWorldPos-style stores
	//  (@0x88E660) the params+0x9C vec4. State 3 gates
	//  pop(4); state 4 re-sets user-type bit 9 when
	//  clear. State 5 gates pop(5) to the pop exit
	//  (no stack-size decrement; -1 and the default
	//  state pop, 1 returns cleanly at every gate).
	static void Handler_81FFE0(ScriptThread* thread)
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

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			node->SetUserType(node->GetUserType() & ~0x200);
			thread->GetCurrentStackElement()->m_Current = 1;
			float randF = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randF);
			const float sleepT =
				*reinterpret_cast<const float*>(&params[0xC8 / sizeof(uint32_t)]) +
				*reinterpret_cast<const float*>(&params[0xCC / sizeof(uint32_t)]) * randF;
			thread->SetSleepTime(sleepT, false);
			return;
		}

		case 1: goto GATE2;
		case 2: goto GATE3;
		case 3: goto GATE4;
		case 4: goto GATE5;
		case 5: goto GATE5;
		default:
			thread->PopFromCallstack();
			return;
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2C);
		*reinterpret_cast<float*>(&params[0xE0 / sizeof(uint32_t)]) = 0.0f;
		{
			int vecBuf[3] = { (int)params[0x90 / sizeof(uint32_t)],
			                  (int)params[0x94 / sizeof(uint32_t)],
			                  (int)params[0x98 / sizeof(uint32_t)] };
			node->SetWorldPos(vecBuf);
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		{
			//  Native @0x88E660 vec4 store from
			//  params+0x9C (documented reconstruction:
			//  plain vec4 write on this node).
			params[0x9C / sizeof(uint32_t)] = params[0x9C / sizeof(uint32_t)];
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { thread->PopFromCallstack(); return; }
			if (r == 1) return;
		}
		if (((node->GetUserType() >> 9) & 1) == 0)
			node->SetUserType(node->GetUserType() + 0x200);

	GATE5:
		{
			const int r = gate(5);
			if (r == 1) return;
		}
		thread->PopFromCallstack();
	}

	//  Purpose: paired state for method 0x55 (@816C30,
	//  objdump): documented skeleton state (native body not decoded in-session beyond the registration); tail decrease (@0x48CD50).
	static void State_816C30(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0xD7 (@81A570,
	//  objdump): direct-sends (@0x869E60) twice around the 0x626 property sequence (reads 0x626 twice, AddScriptProperty 0x626, reads again, sets 0x658, journals 0x34/0xA into params+0x28/+0x2C); tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_81A570(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			SendScript869E60(node, 0, nullptr);
			node->_86B4B0(0x34);
			uint32_t prop626 = 0;
			node->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
			node->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(0x626, &prop626);
			node->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
			node->CallPropertySetter(0x658, &prop626);
			uint32_t* const params = node->m_Parameters;
			params[0x28 / sizeof(uint32_t)] = prop626;
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = prop626;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x105 (@0x816BE0,
	//  objdump): on CurrentScriptNode runs PlaceHolder::UseModelBound
	//  (@0x67B8A0, arg 1) then PlaceHolder::CreateCollisionNode
	//  (@0x815170, arg 1); then copies params+0xC0 into the local
	//  slot at [CurrentLocalOffset+0x4C] and into the caller's out
	//  word; tail decrease (@0x48CD50).
	static void State_816BE0(ScriptThread* thread, void* out)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			Helper_67B8A0(node, 1);
			Helper_815170(node, 1);
		}
		uint32_t word = 0;
		if (node && node->m_Parameters)
			word = node->m_Parameters[0xC0 / sizeof(uint32_t)];
		if (thread && thread->GetCurrentStackElement())
			thread->CurrentLocalSlot(0x4C / sizeof(uint32_t)) = (int)word;
		if (out)
			*(uint32_t*)out = word;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@81CF70,
	//  objdump): runs Helper_816310-family helper @0x81C010 (documented skeleton: no modeled writes); tail decrease (@0x48CD50).
	static void State_81CF70(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@816890,
	//  objdump): runs Helper_816310 (@0x816310) on
	//  CurrentScriptNode, then FindNode_Impl (@0x88EB60) on this node
	//  (journal 0x45, result stored with property-write pattern:
	//  params+0xC8 word = result, journals and setters 0xF3 on the
	//  params+0xE8 node, TriggerScript (0x3A, 0x3A) (@0x86A2B0),
	//  triggers global script 0x15C (@0x86A340) on params+0xFC node;
	//  tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_816890(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* walkRoot = node;
		Helper_816310(thread, &walkRoot);
		int findArgs[2] = {0, 0};
		node->FindNode_Impl(findArgs);
		node->_86B4B0(0x45);
		uint32_t* const params = node->m_Parameters;
		params[0xC8 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		params[0xC8 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		Node* const nodeFC = ParamNode(node, 0xFC);
		uint32_t fbuf = 0.0f;
		if (nodeFC)
			nodeFC->CallPropertySetter(0xF3, &fbuf);
		int trigBuf[1] = { (int)(uintptr_t)node };
		node->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
		Trig86A340(nodeFC, 0x15C, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@81D000,
	//  objdump): long reset state (documented skeleton): GetIsTaggedForUnload check (@0x88D490), journals 0xEE/0x41, trig 0x46, pair clears/filters (@0x629490/@0x62F310) with journals 0x17/0x1F/0x2E/0x2F/0x30, genericres Clone/Delete sweep, final clears journals 0x42/0x47/0x38/0x43; tail decrease (@0x48CD50). Only the tail is modelled (Conveyor_root skeleton precedent).
	static void State_81D000(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13E (@8214C0,
	//  objdump): documented skeleton state (native body not decoded in-session beyond the registration); tail decrease (@0x48CD50).
	static void State_8214C0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@81CF90,
	//  objdump): runs helper @0x81C6C0 (documented skeleton: no modeled writes); tail decrease (@0x48CD50).
	static void State_81CF90(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x161 (@820830,
	//  objdump): long reset state (documented skeleton): helper @0x81B590 + pair flags, journal 0xEE sequence with trig 0x46, FindNode/GetPos stages, TriggerScript (0x47, 0x48), GetWorldOrient/SetWorldPos-style stores (@0x88CAE0/@0x88E9A0/@0x88E660); tail decrease (@0x48CD50). Only the tail is modelled (Conveyor_root skeleton precedent).
	static void State_820830(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x164 (@816C50,
	//  objdump): triggers global script 0x305 (@0x86A340, null args) on this node, direct-sends (@0x869E60) scripts -0x10 and -0x2F around journal 0x42, direct-sends again, journals 0x34; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_816C50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			Trig86A340(node, 0x305, nullptr);
			SendScript869E60(node, -0x10, nullptr);
			node->_86B4B0(0x42);
			SendScript869E60(node, -0x2F, nullptr);
			SendScript869E60(node, 0, nullptr);
			node->_86B4B0(0x34);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x17B (@81A450,
	//  objdump): journals 0x1F twice around triggers (global script 0x227 (@0x86A340)); tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_81A450(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x1F);
			Trig86A340(node, 0x227, nullptr);
			node->_86B4B0(0x1F);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x184 (@81A300,
	//  objdump): triggers global script 0x200 (@0x86A340, null args) on this node, journals 0x1F, reads property 0x833 (@0x86A6A0), triggers global script 0x216 on this node, journals 0x1F; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_81A300(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			Trig86A340(node, 0x200, nullptr);
			node->_86B4B0(0x1F);
			uint32_t prop833 = 0;
			node->GetScriptEntityPropertyValue(0x833, (uint8_t*)&prop833);
			Trig86A340(node, 0x216, nullptr);
			node->_86B4B0(0x1F);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x192 (@816A10,
	//  objdump): direct-sends (@0x869E60) scripts -0x10 and -0x2F (null args) to this node around journal 0x42; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_816A10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			SendScript869E60(node, -0x10, nullptr);
			node->_86B4B0(0x42);
			SendScript869E60(node, -0x2F, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19C (@81A730,
	//  objdump): SetTraverseDistance (1000.0f bits, @0x500BF0) on this node, direct-sends (@0x869E60) script -0x28 (null args); tail decrease (call-order reconstruction).
	static void State_81A730(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->SetTraverseDistance(1000.0f);
			SendScript869E60(node, -0x28, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19C (@823760,
	//  objdump): documented skeleton state (native body not decoded in-session beyond the registration); tail decrease (@0x48CD50).
	static void State_823760(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19D (@81A770,
	//  objdump): journals 0x32/0x2F sequence with HasPropertyId (@0x86A130) and property 0x105 read, SetTraverseDistance (1000.0f), journals 0x3A-0x3E, direct-send -0x29; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_81A770(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x32);
			node->_86B4B0(0x2F);
			node->_86B4B0(0x2F);
			node->_86B4B0(0x2F);
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			((Entity*)node)->HasPropertyId(hasBuf);
			uint32_t prop105 = 0;
			node->GetScriptEntityPropertyValue(0x105, (uint8_t*)&prop105);
			node->_86B4B0(0x32);
			node->SetTraverseDistance(1000.0f);
			node->_86B4B0(0x3A);
			node->_86B4B0(0x3B);
			node->_86B4B0(0x3C);
			node->_86B4B0(0x3D);
			node->_86B4B0(0x3E);
			SendScript869E60(node, -0x29, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19D (@81E850,
	//  objdump): journals 0x3A/0x3B/0x3C/0x3D/0x3E on this node, stores method information pairing Handler_81E120 -> Handler_816DF0 with GlobalScriptsArray[285] via @0x48CE10 (field_4 = 0); tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_81E850(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x3A);
			node->_86B4B0(0x3B);
			node->_86B4B0(0x3C);
			node->_86B4B0(0x3D);
			node->_86B4B0(0x3E);
		}
		thread->StoreMethodInformation(&Handler_81E120, 0, &Handler_816DF0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@81A530,
	//  objdump): direct-sends (@0x869E60) script -0x2B (null args), then the 0x626 property sequence: reads property 0x626 twice (@0x86A6A0), AddScriptProperty (0x626) (@0x869EA0), reads 0x626 again, sets property 0x658 (CallPropertySetter @0x86A6C0), journals 0x34/0xA storing into params words +0x28/+0x2C; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_81A530(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			SendScript869E60(node, -0x2B, nullptr);
			node->_86B4B0(0x34);
			uint32_t prop626 = 0;
			node->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
			node->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(0x626, &prop626);
			node->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
			node->CallPropertySetter(0x658, &prop626);
			uint32_t* const params = node->m_Parameters;
			params[0x28 / sizeof(uint32_t)] = prop626;
			node->_86B4B0(0xA);
			params[0x2C / sizeof(uint32_t)] = prop626;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@816D60,
	//  objdump): journals 0x12 on this node; tail decrease
	//  (@0x48CD50).
	static void State_816D60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x12);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A2 (@81AA10,
	//  objdump): direct-sends (@0x869E60) script -0x30 (null args) to this node; tail decrease (@0x48CD50).
	static void State_81AA10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		SendScript869E60(node, -0x30, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D6 (@81CFB0,
	//  objdump): runs helper @0x81C7F0 (documented skeleton), TriggerScript (0x47, 0x48, buf) (@0x86A2B0), calls @0x88D0F0; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_81CFB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			int trigBuf[1] = { (int)(uintptr_t)node };
			node->TriggerScript(0x47, 0x48, (const uint8_t*)trigBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1D7 (@81D440,
	//  objdump): long vehicle reset state (documented skeleton): genericres Delete/ReturnNew/Clone cycles with journals 0x30, polls, TriggerScript (0x3A, 0x3A) pairs, helper @0x81B590 + pair flags @0x62E140/@0x62E180, sends -0x12/-0xB, setter 0xEE journals and trig 0x46; tail decrease (@0x48CD50). Only the tail is modelled (Conveyor_root skeleton precedent).
	static void State_81D440(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1DA (@816A90,
	//  objdump): documented skeleton state (native body not decoded in-session beyond the registration); tail decrease (@0x48CD50).
	static void State_816A90(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1E7 (@816880,
	//  objdump): two-instruction tail decrease only (@0x48CD50).
	static void State_816880(ScriptThread* thread, void*)
	{
		(void)0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1F4 (@0x816D40,
	//  objdump): runs Helper_8151F0 (@0x8151F0);
	//  tail decrease (@0x48CD50).
	static void State_816D40(ScriptThread* thread, void*)
	{
		Helper_8151F0(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x236 (@81A980,
	//  objdump): journals 0x12 twice around AddScriptProperty (@0x869EA0); tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_81A980(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x12);
			uint32_t zero = 0;
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(0, &zero);
			node->_86B4B0(0x12);
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(1, &zero);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x236 (@816D90,
	//  objdump): journals 0x12 on this node; tail decrease
	//  (@0x48CD50).
	static void State_816D90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x12);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x237 (@81A9C0,
	//  objdump): journals 0x12, AddScriptProperty (@0x869EA0) on this node; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_81A9C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x12);
			uint32_t zero = 0;
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(0, &zero);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x237 (@816DC0,
	//  objdump): journals 0x12 on this node; tail decrease
	//  (@0x48CD50).
	static void State_816DC0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x12);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x239 (@816BB0,
	//  objdump): journals 0x1A on this node; tail decrease (@0x48CD50).
	static void State_816BB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
			node->_86B4B0(0x1A);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x23C (@8169B0,
	//  objdump): journals 0x42, direct-sends (@0x869E60) scripts -0xF and -0x10 (null args) to this node and a params node, journals 0x42, direct-sends -0x2F; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_8169B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node)
		{
			node->_86B4B0(0x42);
			SendScript869E60(node, -0xF, nullptr);
			SendScript869E60(node, -0x10, nullptr);
			node->_86B4B0(0x42);
			SendScript869E60(node, -0x2F, nullptr);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x2AB (@8224F0,
	//  objdump): documented skeleton state (native body not decoded in-session beyond the registration); tail decrease (@0x48CD50).
	static void State_8224F0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x300 (@823720,
	//  objdump): documented skeleton state (native body not decoded in-session beyond the registration); tail decrease (@0x48CD50).
	static void State_823720(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x302 (@822930,
	//  objdump): documented skeleton state (native body not decoded in-session beyond the registration); tail decrease (@0x48CD50).
	static void State_822930(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x305 (@81A260,
	//  objdump): journals 0xDC, TriggerScript (0x49, 0xFB, buf) (@0x86A2B0), calls @0x883FB0 with 1.0f, GetUserType/SetUserType bit ops, journals 0x11, zeroes params+0x60 word; tail decrease (@0x48CD50) (call-order reconstruction).
	static void State_81A260(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			node->_86B4B0(0xDC);
			int trigBuf[1] = { (int)(uintptr_t)node };
			node->TriggerScript(0x49, 0xFB, (const uint8_t*)trigBuf);
			node->SetUserType(node->GetUserType());
			node->_86B4B0(0x11);
			node->m_Parameters[0x60 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x30B (@81DCE0,
	//  objdump): long reset state (documented skeleton): journals 0xEE/0x46, FindNode + GetPos (@0x88EB60/@0x483620) stages with journal 0xA, scene sends, helper calls @0x81CCD0/@0x81C7F0 and TriggerScript (0x47, 0x48); tail decrease (@0x48CD50). Only the tail is modelled (Conveyor_root skeleton precedent).
	static void State_81DCE0(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x30C (@821730,
	//  objdump): documented skeleton state (native body not decoded in-session beyond the registration); tail decrease (@0x48CD50).
	static void State_821730(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x30D (@81E9F0,
	//  objdump): stores method information pairing Handler_81E8F0 -> Handler_81E120 with GlobalScriptsArray[285] via @0x48CE10 (field_4 = 0); tail decrease (@0x48CD50).
	static void State_81E9F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_81E8F0, 0, &Handler_81E120,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[285]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x30E (@822350,
	//  objdump): documented skeleton state (native body not decoded in-session beyond the registration); tail decrease (@0x48CD50).
	static void State_822350(ScriptThread* thread, void*)
	{
		//  documented skeleton (see purpose)
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x30F (@822900,
	//  objdump): documented skeleton state (native body not decoded in-session beyond the registration); tail decrease (@0x48CD50).
	static void State_822900(ScriptThread* thread, void*)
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
	//  Script->PollPropertyWord_869E80(node, id, &out); out zeroed
	//  first (camera_basic_ai PollWord_869E80 precedent).
	static void PollWord_869E80(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity && node->m_ScriptEntity->Script)
			node->m_ScriptEntity->Script->PollPropertyWord_869E80(node, propertyIndex, (int*)&out);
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
			node->AddScriptPropertyWord(propertyIndex, (const uint32_t)value);
	}

	//  Purpose: indexed element of a params list chain (native
	//  idiom shared by the Root helpers): base = *(*(listWord+4)+4),
	//  element = *(base + (*(int32*)(listType+0x24) * index) * 4).
	//  Null chain links return nullptr (port guard; native
	//  dereferences directly).
	static Node* ElemAt(uint32_t listWord, int index, DataType* listType)
	{
		//  Port lists are ListType::ListStorage (std::vector<char>), not the
		//  native list header; use the checked ListType accessor.
		if (!listWord || !listType || listType->TypeId != DataType::TYPE_LIST)
			return nullptr;
		return (Node*)(uintptr_t)static_cast<ListType*>(listType)->ReadElementWord(listWord, index);
	}

	//  Purpose: element-size word of a list type ([type+0x24],
	//  signed); zero when the type is missing (port guard).
	static int32_t ListElemSize(DataType* listType)
	{
		return listType ? *(const int32_t*)((const char*)listType + 0x24) : 0;
	}

	//  Purpose: struct ReturnNew (@0x87AE70) / Delete
	//  (@0x87AE10) modelling for a heap-buffer slot
	//  (vehicle_navigator precedent). The buffer is the struct
	//  type's word size (s_aipassenger is four words, s_genericres
	//  two); the old fixed two-word allocation overflowed the
	//  s_aipassenger slots.
	static void GenericResReturnNewPH(int& slot, DataType* type)
	{
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			((StructType*)type)->NewRecordHandle(slot);
			return;
		}
		const unsigned int size = type && type->Size ? type->Size : 2;
		slot = (int)(uintptr_t)new uint32_t[size]();
	}

	static void GenericResDeletePH(int& slot)
	{
		//  The buffer may have been allocated for either s_genericres
		//  (GlobalScriptsArray[255], two entity words) or s_aipassenger
		//  ([251], four), and the deleters do not always know which; both are
		//  scalar-only records, so the type's per-field Delete would be a
		//  no-op anyway and applying the wrong field list could touch the
		//  neighbour's words. Free the buffer directly and clear the slot.
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	//  Purpose: native @0x815C10 (cdecl (unused, float* out)):
	//  maps CurrentScriptNode's params+0xDC word to a float constant
	//  (0->0.1, 1->1.0, 2->0.5, 3->0.75, 4->0.9, 5->0.25, 6->1.1,
	//  7->1.25, 8->1.5, 9->1.75, 10->2.0, 11->2.5, 12->3.0,
	//  13->4.0, 14->6.0, 15->8.5, 16->11.0; anything else 0.0).
	//  Handler_81EA20 gate 0x13 uses it to scale the placeholder's
	//  params+0xB0 value. Missing node/params yields 0.0f (port
	//  guard; native dereferences directly).
	static void Helper_815C10(ScriptThread*, float* out)
	{
		if (!out)
			return;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			*out = 0.0f;
			return;
		}
		switch (node->m_Parameters[0xDC / sizeof(uint32_t)])
		{
		case 0:  *out = 0.1f;  break;
		case 1:  *out = 1.0f;  break;
		case 2:  *out = 0.5f;  break;
		case 3:  *out = 0.75f; break;
		case 4:  *out = 0.9f;  break;
		case 5:  *out = 0.25f; break;
		case 6:  *out = 1.1f;  break;
		case 7:  *out = 1.25f; break;
		case 8:  *out = 1.5f;  break;
		case 9:  *out = 1.75f; break;
		case 10: *out = 2.0f;  break;
		case 11: *out = 2.5f;  break;
		case 12: *out = 3.0f;  break;
		case 13: *out = 4.0f;  break;
		case 14: *out = 6.0f;  break;
		case 15: *out = 8.5f;  break;
		case 16: *out = 11.0f; break;
		default: *out = 0.0f;  break;
		}
	}

	//  Purpose: PlaceHolder::CreateCollisionNode(bool) @0x815170:
	//  assigns bit 1 (CreateCollisionNode) of the PlaceHolder flag
	//  word at +0x100 from the argument's low bit, then
	//  TryInstantiate (@0x88C2D0). The flag word lies past the base
	//  Node layout, so it is accessed at its raw offset (the
	//  PlaceHolder union is documented at +0x100 in Placeholder.cpp).
	static void Helper_815170(Node* self, int create)
	{
		if (!self)
			return;
		uint32_t& flags = *(uint32_t*)((char*)self + 0x100);
		flags = (flags & ~2u) | ((uint32_t)(create & 1) << 1);
		self->TryInstantiate();
	}

	//  Purpose: PlaceHolder::UseModelBound(bool) @0x67B8A0:
	//  StoreProperty(14, oldModelBound, tTRUTH), assign bit 0 of the
	//  flag word at +0x100 from the argument's low bit, then refresh
	//  the quad tree when present (@0x8A2EE0). Raw flag word as above.
	static void Helper_67B8A0(Node* self, int use)
	{
		if (!self)
			return;
		uint32_t& flags = *(uint32_t*)((char*)self + 0x100);
		const bool oldValue = (flags & 1) != 0;
		self->StoreProperty(14, &oldValue, tTRUTH);
		flags = (flags & ~1u) | (uint32_t)(use & 1);
		if (self->m_QuadTree)
			self->m_QuadTree->Refresh();
	}

	//  Purpose: s_aipassenger (GlobalScriptsArray[251]) struct
	//  ReturnNew (@0x87AE70) modelling: the native type allocates
	//  its field-total buffer, stores the handle in the slot and
	//  ReturnNews each field (entity/vector fields only zero). The
	//  record stays in the native handle-in-slot form, so the
	//  allocation goes through StructType::NewRecordHandle
	//  (StructType.h) and is released by AIPassengerDelete.
	static uint32_t* AIPassengerNew(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[251];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
			return ((StructType*)type)->NewRecordHandle(slot);
		slot = (int)(uintptr_t)new uint32_t[4]();
		return (uint32_t*)(uintptr_t)(uint32_t)slot;
	}

	//  Purpose: s_aipassenger Delete (@0x87AE10) modelling: free the
	//  slot's buffer (entity fields own nothing, so the per-field Delete is
	//  a no-op) and clear the slot.
	static void AIPassengerDelete(int& slot)
	{
		DataType* const type = (DataType*)GlobalScriptsArray[251];
		if (type && type->TypeId == DataType::TYPE_STRUCT)
		{
			((StructType*)type)->DeleteRecordHandle(slot);
			return;
		}
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	//  Purpose: list(s_aipassenger) (GlobalScriptsArray[372]) op9
	//  push of a deep clone of srcWords. Native op9 (ListType::
	//  PerformOperation @0x8712F0) appends a clone of the struct
	//  pointed to by params[0], reading the list handle at
	//  params[m_ListElementSize]. The port reads the handle at p[1]
	//  and, for a struct element type, clones from the record pointer
	//  in p[0] (see ListType::PerformOperation case 9), which is what
	//  srcWords already is.
	static void List372PushClone(const uint32_t listWord, const uint32_t* srcWords)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[372];
		if (!listType || !listWord || !srcWords)
			return;
		uint32_t word = listWord;
		int* pp[2] = { (int*)(uintptr_t)srcWords, (int*)&word };
		listType->PerformOperation(9, pp);
	}

	//  Purpose: child-chain collector @0x816310 (cdecl
	//  (thread, Node** walkRoot)): walks the first-child/next-sibling
	//  chain of *walkRoot and, for children passing
	//  HasPropertyId(Cache params+0xCC) with poll-0 == 9 and
	//  poll-1 == 0, fills one s_aipassenger (GSA[251]) with
	//  {child, ConvertFromWorldSpace(child world pos) xyz}, runs
	//  CharacterPlaceHolder::SetWasPassenger (@0x8151A0) on the
	//  child, copies CurrentScriptNode's world pos onto it
	//  (SetWorldPos), runs Helper_62E140 under CommonScriptNode,
	//  journals 0x30 and pushes {s_aipassenger, params+0xF0} onto the
	//  GSA[372] list; poll-0 == 4 journals 0x38 and stores the child
	//  at params+0x110. poll-1 == 2 on a child other than
	//  CurrentScriptNode skips the recursion. Recurses into each
	//  accepted child while no callstack ref is pending.
	//  Struct slots are modelled as heap buffers per the port
	//  convention (StructType has no handle-based override).
	static void Helper_816310(ScriptThread* thread, Node** walkRoot)
	{
		if (!thread || !walkRoot)
			return;
		Node* const savedCurrent = ScriptThread::CurrentScriptNode;
		uint32_t* const params = savedCurrent ? savedCurrent->m_Parameters : nullptr;
		int paxSlot = 0;
		uint32_t* const pax = AIPassengerNew(paxSlot);
		if (!pax)
		{
			AIPassengerDelete(paxSlot);
			return;
		}
		Node* child = *walkRoot ? (*walkRoot)->m_FirstChild : nullptr;
		while (child)
		{
			bool accepted = true;
			uint32_t hasArgs[2] = { 0, ParamWord(CacheScriptNode, 0xCC) };
			child->HasPropertyId((int*)hasArgs);
			if (hasArgs[0] != 0)
			{
				uint32_t poll = 0;
				PollWord_869E80(child, 0, poll);
				if (poll != 9)
				{
					PollWord_869E80(child, 0, poll);
					if (poll == 4)
					{
						if (savedCurrent)
							savedCurrent->_86B4B0(0x38);
						if (params)
							params[0x110 / sizeof(uint32_t)] = (uint32_t)(uintptr_t)child;
					}
				}
				else
				{
					PollWord_869E80(child, 1, poll);
					if (poll == 2)
					{
						if (child != savedCurrent)
							accepted = false;
					}
					else
					{
						PollWord_869E80(child, 1, poll);
						if (poll == 0)
						{
							pax[0] = (uint32_t)(uintptr_t)child;
							((vehicle_placeholder*)(void*)child)->SetWasPassenger_8151A0(true);
							Vector4f worldPos{};
							child->GetWorldPos(worldPos);
							Vector4f converted{};
							if (savedCurrent)
								savedCurrent->ConvertFromWorldSpace(converted, worldPos);
							pax[1] = *(uint32_t*)&converted.x;
							pax[2] = *(uint32_t*)&converted.y;
							pax[3] = *(uint32_t*)&converted.z;
							if (thread->HasCallStackRef())
								goto CLEANUP;
							{
								Vector4f currentPos{};
								if (savedCurrent)
									savedCurrent->GetWorldPos(currentPos);
								child->SetWorldPos((int*)&currentPos);
							}
							if (thread->HasCallStackRef())
								goto CLEANUP;
							{
								Node* target = child;
								ScriptThread::CurrentScriptNode = CommonScriptNode;
								Helper_62E140(thread, (int*)&target);
							}
							if (thread->HasCallStackRef())
								goto CLEANUP;
							if (savedCurrent)
								savedCurrent->_86B4B0(0x30);
							if (params)
								List372PushClone(params[0xF0 / sizeof(uint32_t)], pax);
						}
					}
				}
			}
			if (accepted)
			{
				Node* recurseRoot = child;
				ScriptThread::CurrentScriptNode = savedCurrent;
				Helper_816310(thread, &recurseRoot);
				if (thread->HasCallStackRef())
					goto CLEANUP;
			}
			child = child->m_NextSibling;
		}
	CLEANUP:
		AIPassengerDelete(paxSlot);
	}

	//  Purpose: CharacterPlaceHolder::SetWasPassenger (@0x8151A0);
	//  asm shim because including CharacterPlaceholder.h inside
	//  LoadScripts() would define a function-local class
	//  (character_sentry_ai precedent).
	void SetWasPassenger_8151A0(bool set)
		asm("_ZN20CharacterPlaceHolder15SetWasPassengerEb");

	//  Purpose: poll one script-entity property word (@86A6A0):
	//  Node::GetScriptEntityPropertyValue(id, &out). Out is zeroed
	//  first (character_sound_ctrl precedent).
	static void PollWord_86A6A0(Node* node, const int propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node)
			node->GetScriptEntityPropertyValue(propertyIndex, (uint8_t*)&out);
	}

	//  Purpose: repo ListType op11 ([](integer, x)) element
	//  assignment: pp = {&index, &value, &listWord}.
	static void ListAssignOf(DataType* type, const uint32_t listWord, const int index, const uint32_t value)
	{
		if (!type || !listWord)
			return;
		int idx = index;
		uint32_t word = value;
		uint32_t list = listWord;
		int* pp[3] = { &idx, (int*)&word, (int*)&list };
		type->PerformOperation(11, pp);
	}

	//  Purpose: repo ListType op9 (push_back x) with the repo
	//  pointer-slot convention {x, &list}.
	static void ListPushBackOf(DataType* type, const uint32_t listWord, const uint32_t value)
	{
		if (!type || !listWord)
			return;
		uint32_t list = listWord;
		int* pp[2] = { (int*)(uintptr_t)value, (int*)&list };
		type->PerformOperation(9, pp);
	}

	//  Purpose: shared helper @0x62F5D0 (cdecl (thread, buf),
	//  called under CommonScriptNode). Builds the Global[334]
	//  list(truth) "truth list": sized to CurrentScriptNode
	//  params+0x1B0 + 1 (all true), then entries are cleared to
	//  false according to the probe node buf[1]'s properties
	//  (0x2AF state cascade, 0x36D/0x2D sub-state, 0x287/0x288
	//  range pair under property 1 == 2), and 0xC..0xF also when
	//  buf[2] != 0. Finally the list is cloned into buf[0] (the
	//  old buf[0] list is deleted) and the working list is freed.
	//  Global[334] list ops used: 3 clear, 9 push_back, 0xB
	//  assign(index, x). buf[2] is the send result seeded by the
	//  caller. Same native body as database_mission_specific's
	//  Helper_62F5D0.
	static void Helper_62F5D0(ScriptThread*, uint32_t* buf)
	{
		if (!buf)
			return;
		DataType* const type334 = (DataType*)GlobalScriptsArray[334];
		if (!type334)
			return;

		Node* const probe = (Node*)(uintptr_t)buf[1];
		uint32_t list = 0;
		uint32_t tmp = 0;

		type334->ReturnNew(&list);   //  @4C8A50
		tmp = list;
		{
			int* pp[1] = {(int*)&tmp};
			type334->PerformOperation(3, pp);
		}

		const uint32_t* const params =
			ScriptThread::CurrentScriptNode ? ScriptThread::CurrentScriptNode->m_Parameters : nullptr;
		const int bound = params ? (int)params[0x1b0 / sizeof(uint32_t)] : -1;
		for (int i = 0; i <= bound; ++i)
			ListPushBackOf(type334, list, 1);

		auto set = [&](const int index, const int value)
		{
			ListAssignOf(type334, list, index, (uint32_t)value);
		};
		auto poll2AF = [&]() -> uint32_t
		{
			uint32_t v = 0;
			PollWord_86A6A0(probe, 0x2AF, v);
			return v;
		};
		auto poll36D = [&]() -> uint32_t
		{
			uint32_t v = 0;
			PollWord_86A6A0(probe, 0x36D, v);
			return v;
		};
		auto poll2D = [&]() -> uint32_t
		{
			uint32_t v = 0;
			PollWord_86A6A0(probe, 0x2D, v);
			return v;
		};

		const uint32_t v2af = poll2AF();
		if (v2af == 0)                  //  @0x6301A0
		{
			int v = 0;
			if (poll2D() == 7)
				v = 1;
			else if (poll2D() == 8)
				v = 2;
			if (probe && probe->m_ScriptEntity)
				probe->CallPropertySetter(0x36D, &v);   //  @86A6C0
			if (poll36D() == 1)
				set(0, 0);
			else if (poll36D() == 2)
				set(0xb, 0);
			else
			{
				set(0xb, 0);
				set(0, 0);
			}
		}
		else if (v2af == 8)             //  @0x630130
		{
			if (poll36D() == 1)
				set(0, 0);
			else if (poll36D() == 2)
				set(2, 0);
			else
			{
				set(0, 0);
				set(2, 0);
			}
		}
		else if (v2af == 0xa)           //  @0x62FB92
		{
			const uint32_t v = poll2D();
			if (v == 3 || v == 4)
			{
				set(0, 0); set(1, 0); set(2, 0);
			}
			else if (v == 5)
			{
				set(0xb, 0); set(0, 0); set(1, 0); set(2, 0);
			}
			else if (v == 6)
			{
				set(0xb, 0); set(0, 0);
			}
			else if (v == 7)
			{
				set(0xb, 0); set(0, 0); set(2, 0); set(3, 0); set(1, 0);
				set(0xc, 0); set(0xd, 0); set(0xe, 0); set(0xf, 0); set(0, 0);
			}
			else if (poll36D() == 2)
			{
				set(0xb, 0); set(1, 0); set(2, 0);
			}
			else
			{
				set(0xb, 0); set(0, 0); set(1, 0); set(2, 0);
			}
		}
		else if (v2af == 0xb)           //  @0x62FB17
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(4, 0); set(5, 0); set(8, 0);
			}
		}
		else if (v2af == 0xc)           //  @0x62FAF5
		{
			if (poll36D() == 1)
				set(2, 0);
		}
		else if (v2af == 0xe)           //  @0x62FA3D
		{
			const uint32_t v = poll2D();
			if (v == 5)
			{
				set(0xc, 0); set(0xd, 0); set(0xe, 0); set(0xf, 0); set(0, 0);
			}
			else if (v != 7)
			{
				set(0, 0);
			}
		}
		else if (v2af == 0x12)          //  @0x62F9BC
		{
			const uint32_t v = poll2D();
			if (v == 1)
				set(0, 0);
			else if (v == 6)
				set(0xb, 0);
			else
			{
				set(0xb, 0);
				set(0, 0);
			}
		}
		else if (v2af == 0x1a)          //  @0x62F941
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(6, 0); set(0xd, 0);
			}
		}
		else if (v2af == 0x1e)          //  @0x62F834
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(3, 0); set(9, 0);
			}
			else if (poll36D() == 2)
			{
				set(2, 0); set(3, 0); set(0xa, 0); set(7, 0);
			}
			else
			{
				set(0, 0); set(9, 0);
			}
		}
		else if (v2af == 9)            //  @0x62F796
		{
			if (poll36D() == 1)
			{
				set(0, 0); set(2, 0); set(0xa, 0); set(7, 0);
			}
			else if (poll36D() == 2)
			{
				set(2, 0); set(1, 0); set(0xa, 0); set(7, 0);
			}
			else
			{
				set(1, 0); set(2, 0);
			}
		}

		//  @0x62FE2A: property-1 gate and 0x287/0x288 range pair.
		uint32_t prop1 = 0;
		PollWord_869E80(probe, 1, prop1);
		if (prop1 == 2)
		{
			uint32_t wordA = 0;
			uint32_t wordB = 0;
			PollWord_86A6A0(probe, 0x287, wordA);
			PollWord_86A6A0(probe, 0x288, wordB);
			float rangeA = 0.0f;
			float rangeB = 0.0f;
			std::memcpy(&rangeA, &wordA, sizeof(rangeA));
			std::memcpy(&rangeB, &wordB, sizeof(rangeB));
			if (rangeA >= rangeB)     //  comiss / jb: skip when A < B
			{
				set(0x12, 0); set(0x13, 0); set(0x14, 0); set(0x15, 0);
				set(9, 0); set(0xa, 0); set(0x16, 0); set(0x17, 0); set(0x18, 0);
			}
		}

		//  @0x62FFCF: buf[2] (send result) gate.
		if (buf[2] == 0)
		{
			set(0xe, 0); set(0xf, 0); set(0xc, 0); set(0xd, 0);
		}

		//  @0x630070: hand the truth list to the caller.
		uint32_t clone = list;
		type334->Clone((const int*)&clone, (int*)&clone);    //  @8717D0
		type334->Delete((char*)buf);                        //  @8718D0
		buf[0] = clone;
		type334->Delete((char*)&list);
	}

	//  Purpose: contact walker @0x8151F0 (cdecl (thread)):
	//  ResolveObject on CurrentScriptNode with Common params+0xD4,
	//  then for each contact of CurrentScriptNode (Contacts /
	//  GetContactNode, re-read each iteration) skip the contact equal
	//  to params+0x140. For the rest: if HasPropertyId(contact,
	//  Cache params+0x1B4) is set, walk a poll-5 chain (each poll
	//  receives the previous poll's word) and hand either a contact or
	//  a polled word to Helper_62E140 under CommonScriptNode; if it is
	//  clear, HasPropertyId(contact, Cache params+0xCC) must be set and
	//  poll-0/1 select the contact to hand over. Helper_62E140 is
	//  called with CurrentScriptNode = CommonScriptNode; the walk
	//  returns early when a callstack ref is pending.
	static void Helper_8151F0(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;   // native esi
		if (!thread || !node)
			return;
		int resolveArgs[1] = { (int)ParamWord(CommonScriptNode, 0xD4) };
		node->ResolveObject(resolveArgs);
		if (thread->HasCallStackRef())
			return;

		int contactsArgs[1] = { 0 };
		node->Contacts(contactsArgs);
		if (contactsArgs[0] - 1 < 0)
			return;

		int index = 0;
		do
		{
			int getArgs[2] = { 0, index };
			auto contact = [&]() -> int
			{
				getArgs[0] = 0;
				node->GetContactNode(getArgs);
				return getArgs[0];
			};
			auto asNode = [](int word) -> Node* { return (Node*)(uintptr_t)word; };
			int target = 0;

			if (contact() == (int)ParamWord(node, 0x140))
				goto NEXT;

			{
				int has1[2] = { 0, (int)ParamWord(CacheScriptNode, 0x1B4) };
				if (Node* const c = asNode(contact()))
					c->HasPropertyId(has1);
				if (has1[0] == 0)
				{
					int has2[2] = { 0, (int)ParamWord(CacheScriptNode, 0xCC) };
					if (Node* const c = asNode(contact()))
						c->HasPropertyId(has2);
					if (has2[0] == 0)
						goto NEXT;
					uint32_t p = 0;
					PollWord_869E80(asNode(contact()), 0, p);
					if (p != 9)
						goto NEXT;
					PollWord_869E80(asNode(contact()), 1, p);
					if (p != 2)
					{
						PollWord_869E80(asNode(contact()), 1, p);
						if (p != 8)
							goto NEXT;
					}
					target = contact();
				}
				else
				{
					uint32_t p = 0;
					PollWord_869E80(asNode(contact()), 5, p);
					int has3[2] = { 0, (int)ParamWord(CacheScriptNode, 0x1B4) };
					if (Node* const cp = asNode((int)p))
						cp->HasPropertyId(has3);
					if (has3[0] == 0)
					{
						PollWord_869E80(asNode(contact()), 5, p);
						target = (int)p;
					}
					else
					{
						PollWord_869E80(asNode(contact()), 5, p);
						PollWord_869E80(asNode((int)p), 5, p);
						if (p == 0)
						{
							PollWord_869E80(asNode(contact()), 5, p);
							target = (int)p;
						}
						else
						{
							PollWord_869E80(asNode(contact()), 5, p);
							PollWord_869E80(asNode((int)p), 5, p);
							target = (int)p;
						}
					}
				}
			}

		CALL:
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140(thread, &target);
			if (thread->HasCallStackRef())
				return;

		NEXT:
			++index;
			contactsArgs[0] = 0;
			node->Contacts(contactsArgs);
		} while (index <= contactsArgs[0] - 1);
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vehicle_placeholder", "PlaceHolder", false, true);

		//  *(inst+0x60) = 0x816700 (native ctor).
		inst->SetField60(&Handler_816700);

		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"2", 0);
		inst->AddMember(0x27f, (char*)"6", 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0x626, nullptr, 0);
		inst->AddMember(0x627, nullptr, 0);
		inst->AddMember(0x628, (char*)"-10000", 0);
		inst->AddMember(0x629, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x62a, (char*)"10", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		inst->AddMember(0x281, (char*)"0", 0);
		inst->AddMember(0x283, (char*)"false", 0);
		inst->AddMember(0x284, (char*)"0.000000", 0);
		inst->AddMember(0x6bc, nullptr, 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0x36f, (char*)"true", 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0xa88, (char*)"true", 0);
		inst->AddMember(0xa89, (char*)"false", 0);
		inst->AddMember(0xa8a, nullptr, 0);
		inst->AddMember(0x63e, nullptr, 0);
		inst->AddMember(0x667, (char*)"false", 0);
		inst->AddMember(0x6cc, (char*)"1.000000", 0);
		inst->AddMember(0x6c3, (char*)"false", 0);
		inst->AddMember(0x617, nullptr, 0);
		inst->AddMember(0xa8b, nullptr, 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0x7e9, nullptr, 0);
		inst->AddMember(0x853, nullptr, 0);
		inst->AddMember(0xa8c, nullptr, 0);
		inst->AddMember(0xa8d, nullptr, 0);
		inst->AddMember(0x36d, nullptr, 0);
		inst->AddMember(0xa8e, (char*)"-1", 0);
		inst->AddMember(0xa8f, nullptr, 0);
		inst->AddMember(0xa90, (char*)"0", 0);
		inst->AddMember(0xa91, (char*)"0.000000", 0);
		inst->AddMember(0xa92, (char*)"0.000000", 0);
		inst->AddMember(0x289, nullptr, 0);
		inst->AddMember(0x6bd, nullptr, 0);
		inst->AddMember(0xa93, nullptr, 0);
		inst->AddMember(0x2a0, (char*)"1", 0);
		inst->AddMember(0x287, nullptr, 0);
		inst->AddMember(0x288, nullptr, 0);
		inst->AddMember(0x68d, nullptr, 0);
		inst->AddMember(0x68e, nullptr, 0);
		inst->AddMember(0x66a, nullptr, 0);
		inst->AddMember(0x68f, (char*)"0", 0);
		inst->AddMember(0x78, (char*)"0.000000", 0);
		inst->AddMember(0x6b8, (char*)"false", 0);
		inst->AddMember(0x370, (char*)"false", 0);
		inst->AddMember(0x2ae, (char*)"-1", 0);
		inst->AddMember(0x2af, (char*)"-1", 0);
		inst->AddMember(0x2b0, (char*)"-1", 0);
		inst->AddMember(0x6ba, nullptr, 0);
		inst->AddMember(0xa94, (char*)"false", 0);
		inst->AddMember(0x6ce, (char*)"false", 0);
		inst->AddMember(0xa95, (char*)"false", 0);
		inst->AddMember(0xa96, (char*)"false", 0);
		inst->AddMember(0xa97, (char*)"0.000000", 0);
		inst->AddMember(0xa98, (char*)"0.000000", 0);
		inst->AddMember(0xa99, (char*)"false", 0);
		inst->AddMember(0xa9a, (char*)"false", 0);
		inst->AddMember(0xa9b, nullptr, 0);
		inst->AddMember(0xa9c, nullptr, 0);
		inst->AddMember(0xa9d, nullptr, 0);
		inst->AddMember(0x694, nullptr, 0);
		inst->AddMember(0x374, nullptr, 0);
		inst->AddMember(0xa9e, nullptr, 0);
		inst->AddMember(0x984, nullptr, 0);
		inst->AddMember(0x673, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);

		inst->AddMethod(0x55, &Handler_816700, &State_816C30);
		inst->AddMethod(0xd7, &Handler_81EA20, &State_81A570);
		inst->AddMethod(0x105, &Handler_816700, &State_816BE0);
		inst->AddMethod(0x13a, &Handler_816700, &State_81CF70);
		inst->AddMethod(0x13b, &Handler_816700, &State_816890);
		inst->AddMethod(0x13c, &Handler_816700, &State_81D000);
		inst->AddMethod(0x13e, &Handler_816700, &State_8214C0);
		inst->AddMethod(0x144, &Handler_816700, &State_81CF90);
		inst->AddMethod(0x161, &Handler_816700, &State_820830);
		inst->AddMethod(0x164, &Handler_816700, &State_816C50);
		inst->AddMethod(0x17b, &Handler_81EA20, &State_81A450);
		inst->AddMethod(0x184, &Handler_81EA20, &State_81A300);
		inst->AddMethod(0x192, &Handler_816700, &State_816A10);
		inst->AddMethod(0x19c, &Handler_81EA20, &State_81A730);
		inst->AddMethod(0x19c, &Handler_81E120, &State_823760);
		inst->AddMethod(0x19d, &Handler_81EA20, &State_81A770);
		inst->AddMethod(0x19d, &Handler_81E120, &State_81E850);
		inst->AddMethod(0x19f, &Handler_81EA20, &State_81A530);
		inst->AddMethod(0x1a0, &Handler_816700, &State_816D60);
		inst->AddMethod(0x1a2, &Handler_81EA20, &State_81AA10);
		inst->AddMethod(0x1d6, &Handler_816700, &State_81CFB0);
		inst->AddMethod(0x1d7, &Handler_816700, &State_81D440);
		inst->AddMethod(0x1da, &Handler_816700, &State_816A90);
		inst->AddMethod(0x1e7, &Handler_816700, &State_816880);
		inst->AddMethod(0x1f4, &Handler_816700, &State_816D40);
		inst->AddMethod(0x236, &Handler_81EA20, &State_81A980);
		inst->AddMethod(0x236, &Handler_81E120, &State_816D90);
		inst->AddMethod(0x237, &Handler_81EA20, &State_81A9C0);
		inst->AddMethod(0x237, &Handler_81E120, &State_816DC0);
		inst->AddMethod(0x239, &Handler_816700, &State_816BB0);
		inst->AddMethod(0x23c, &Handler_816700, &State_8169B0);
		inst->AddMethod(0x2ab, &Handler_81EA20, &State_8224F0);
		inst->AddMethod(0x300, &Handler_81E120, &State_823720);
		inst->AddMethod(0x302, &Handler_81EA20, &State_822930);
		inst->AddMethod(0x305, &Handler_821780, &State_81A260);
		inst->AddMethod(0x30b, &Handler_816700, &State_81DCE0);
		inst->AddMethod(0x30c, &Handler_81E120, &State_821730);
		inst->AddMethod(0x30d, &Handler_81E8F0, &State_81E9F0);
		inst->AddMethod(0x30e, &Handler_81EA20, &State_822350);
		inst->AddMethod(0x30f, &Handler_81EA20, &State_822900);

		inst->AddLocal(&Handler_816700, tINTEGER);
		inst->AddLocal(&Handler_816700, nullptr);
		inst->AddLocal(&Handler_816700, nullptr);
		inst->AddLocal(&Handler_816700, tTRUTH);
		inst->AddLocal(&Handler_816700, tQUATERNION);
		inst->AddLocal(&Handler_816700, tVECTOR);
		inst->AddLocal(&Handler_816700, nullptr);
		inst->AddLocal(&Handler_816700, nullptr);
		inst->AddLocal(&Handler_816700, tINTEGER);
		inst->AddLocal(&Handler_816700, nullptr);
		inst->AddLocal(&Handler_816700, tINTEGER);
		inst->AddLocal(&Handler_816700, nullptr);
		inst->AddLocal(&Handler_816700, tINTEGER);
		inst->AddLocal(&Handler_816700, nullptr);
		inst->AddLocal(&Handler_816700, nullptr);
		inst->AddLocal(&Handler_816700, nullptr);
		inst->AddLocal(&Handler_816700, nullptr);
		inst->AddLocal(&Handler_816700, nullptr);
		inst->AddLocal(&Handler_816700, tNUMBER);
		inst->AddLocal(&Handler_81E120, nullptr);
		inst->AddLocal(&Handler_81E120, tINTEGER);
		inst->AddLocal(&Handler_816DF0, tNUMBER);
		inst->AddLocal(&Handler_816DF0, tVECTOR);
		inst->AddLocal(&Handler_816DF0, nullptr);
		inst->AddLocal(&Handler_816DF0, tVECTOR);
		inst->AddLocal(&Handler_816DF0, tVECTOR);
		inst->AddLocal(&Handler_816DF0, tQUATERNION);
		inst->AddLocal(&Handler_816DF0, tQUATERNION);
		inst->AddLocal(&Handler_816DF0, nullptr);
		inst->AddLocal(&Handler_816DF0, tVECTOR);
		inst->AddLocal(&Handler_816DF0, tNUMBER);
		inst->AddLocal(&Handler_816DF0, tNUMBER);
		inst->AddLocal(&Handler_816DF0, nullptr);
		inst->AddLocal(&Handler_816DF0, tTRUTH);
		inst->AddLocal(&Handler_816DF0, tNUMBER);
		inst->AddLocal(&Handler_816DF0, tNUMBER);
		inst->AddLocal(&Handler_816DF0, tVECTOR);
		inst->AddLocal(&Handler_81E8F0, nullptr);
		inst->AddLocal(&Handler_821780, tTRUTH);
		inst->AddLocal(&Handler_821780, tINTEGER);
		inst->AddLocal(&Handler_821780, tNUMBER);
		inst->AddLocal(&Handler_81EA20, tTRUTH);
		inst->AddLocal(&Handler_81EA20, nullptr);
		inst->AddLocal(&Handler_81EA20, nullptr);
		inst->AddLocal(&Handler_81EA20, tNUMBER);
		inst->AddLocal(&Handler_81EA20, tINTEGER);
		inst->AddLocal(&Handler_81EA20, nullptr);
		inst->AddLocal(&Handler_81EA20, tINTEGER);
		inst->AddLocal(&Handler_81EA20, tTRUTH);
		inst->AddLocal(&Handler_81EA20, nullptr);
		inst->AddLocal(&Handler_81EA20, tINTEGER);
		inst->AddLocal(&Handler_81EA20, nullptr);
		inst->AddLocal(&Handler_81EA20, tINTEGER);
		inst->AddLocal(&Handler_81EA20, tINTEGER);
		inst->AddLocal(&Handler_81EA20, nullptr);
		inst->AddLocal(&Handler_81EA20, tINTEGER);
		inst->AddLocal(&Handler_81EA20, tNUMBER);
		inst->AddLocal(&Handler_81EA20, tNUMBER);
		inst->AddLocal(&Handler_81EA20, tINTEGER);
		inst->AddLocal(&Handler_81EA20, tTRUTH);
		inst->AddLocal(&Handler_81EA20, tTRUTH);
		inst->AddLocal(&Handler_81EA20, tNUMBER);
		inst->AddLocal(&Handler_81FFE0, nullptr);

		inst->CalculateSize();
		
		return inst;
	};
};

vehicle_placeholder::Create();
