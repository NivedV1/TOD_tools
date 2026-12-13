// vehicle_navigator script class. Native ctor @0x814C60: Scriptbaked
// ctor 0x48A530 ("vehicle_navigator", "Node", 0, 1),
// field_60 = 0x8112C0, 9 AddMember calls (native order),
// 15 AddMethod calls (push order state, thread, id) and
// 40 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x90: thread 0x810AA0, state 0x810D90
//   method 0x91: thread 0x810AA0, state 0x810EF0
//   method 0x11e: thread 0x810A50, state 0x811290
//   method 0x13a: thread 0x8112C0, state 0x811340
//   method 0x15b: thread 0x810AA0, state 0x810B30
//   method 0x15f: thread 0x810AA0, state 0x810D10
//   method 0x16a: thread 0x810AA0, state 0x810B60
//   method 0x16c: thread 0x811AE0, state 0x814A40
//   method 0x16c: thread 0x811380, state 0x811AB0
//   method 0x16c: thread 0x810AA0, state 0x810FD0
//   method 0x16e: thread 0x810AA0, state 0x810F50
//   method 0x16f: thread 0x810AA0, state 0x810F90
//   method 0x170: thread 0x810AA0, state 0x814BC0
//   method 0x171: thread 0x811AE0, state 0x814A70
//   method 0x172: thread 0x811100, state 0x814B90
class vehicle_navigator : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x8112C0
	//  (field_60; thread handler for method 0x13A;
	//  AddLocal (tTRUTH) proc, objdump): states 1/2
	//  pop-wait via @0x48E8F0(2) when a saved callstack ref
	//  exists (result 1 returns, -1 decrements the stack
	//  size word and pops, other results and no-ref fall
	//  into the park epilogue; default state takes the
	//  decrement pop path); state 0 adjusts the stack by
	//  1 (@0x48E6A0) into the park epilogue (state=1,
	//  sleep flags, scene-time read, sleep-until -1).
	static void Handler_8112C0(ScriptThread* thread)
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

	//  Purpose: park-variant thread handler @0x810AA0
	//  (thread handler for methods
	//  0x90/0x91/0x15B/0x15F/0x16A/0x16C/0x16E/0x16F/0x170,
	//  objdump): states 1/2 pop-wait via @0x48E8F0(2) when
	//  a saved callstack ref exists (result 1 returns, -1
	//  pops the callstack with no stack-size decrement,
	//  other results and no-ref fall into the park
	//  epilogue; default state pops with no decrement);
	//  state 0 journals 8 on this node, zeroes
	//  params+0x3C, then the park epilogue (state=1, sleep
	//  flags, scene-time read, sleep-until -1) with no
	//  AdjustStackSize call.
	static void Handler_810AA0(ScriptThread* thread)
	{
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			if (node)
			{
				node->_86B4B0(8);
				if (node->m_Parameters)
					node->m_Parameters[0x3C / sizeof(uint32_t)] = 0;
			}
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
					thread->PopFromCallstack();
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

	//  Purpose: navigator thread handler @0x810A50 (thread
	//  handler for method 0x11E; AddLocal (nullptr) proc;
	//  transition target of states 0x810B30/0x811290/
	//  0x811340, objdump): states 1/2 pop-wait via
	//  @0x48E8F0(2) when a saved callstack ref exists
	//  (result 1 returns; -1, other results, no-ref and
	//  the default state pop the callstack with no
	//  stack-size decrement); state 0 sets state 1 and
	//  SetSleepTime(-1.0f, false) (@0x48F2E0) with no
	//  stack adjust.
	static void Handler_810A50(ScriptThread* thread)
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

	//  Purpose: navigator steering thread handler
	//  @0x811AE0 (thread handler for methods
	//  0x16C/0x171/0x172; AddLocal (tNUMBER)/(tVECTOR)/
	//  (tTRUTH) procs; transition target of states
	//  0x811AB0/0x814A40/0x814B90/0x814BC0): 38-state
	//  machine on the current stack element's m_Current
	//  (jump table @0x81499C) over 40 thread local slots
	//  (slot0-3 working diff vec3 + slot2 zeroed at gates
	//  12/13, slot4-15 float constants, slot17/18 vehicle
	//  pos z, slot19 setter echo, slot20 genericres
	//  handle, slot21 sweep index, slot22 diff length,
	//  slot23 scale, slot24-26 converted direction,
	//  slot27-30 steering vec4 lanes). State 0 adjusts
	//  by 40 (@0x48E6A0), ReturnNews slot20
	//  (GlobalScriptsArray[251] @0x87AE70) with the
	//  {0,0,0,1} pool vec4 in slots 31-34, journals 8,
	//  params+0x3C = 0, slot0f = 0 and seeds float slots
	//  4-15 (0.025, 0.03, 1.0, 0, 0, 10, 10, 30, 0.01,
	//  -0.0495, 1.495, 0.1); slot17 = vehicle-node
	//  params+0x2B0 node's GetPos (@0x483620) z, slot18
	//  = 0; global script 0xB8 (@0x86A340, null args) on
	//  the vehicle params+0x50 node through the
	//  node+0x40 -> params+0x4C chain. State 1 gates
	//  pop(1): TriggerScript (0x3A, 0x3A, {node+0x40
	//  word}) (@0x86A2B0) on the params+0x50 node.
	//  State 2 gates pop(2): a zero params+0x20 word
	//  skips to the state-11 diff body; poll property
	//  0x18 (@0x869E80) on it zero goes to the gate-6
	//  branch (params+0x1C nonzero: params+0x50-node
	//  params+0xE8 = Common+0xBC + Common+0xD0 words,
	//  gate 6; zero: params+0xE8 = Common+0xBC word
	//  only, gate 7); nonzero zeroes params+0x50-node
	//  params+0xEC. State 3: params+0xE8 = BC + D0.
	//  State 4: property 0xF3 = params+0x4C-node
	//  params+0x98f + 2.0f (CallPropertySetter
	//  @0x86A6C0), slot19f = that base float,
	//  params+0x50-node params+0xF0f =
	//  params+0x4C-node params+0x9Cf. State 5 gates
	//  pop(5) (no-ref falls through too) into the sweep:
	//  slot21 = -1, Delete + ReturnNew slot20, then per
	//  element of the params+0x4C-node params+0xF4
	//  list372 chain (journal 0x30 on that node): Clone
	//  (@0x87AD80) the element into slot20, poll
	//  property 3 on its first-word node (zero loops);
	//  poll property 3 again, TriggerScript (0x3A, 0x3A,
	//  {poll}) on the params+0x50 node, gate pop(0xA)
	//  (state 10 entry) back into the loop. Exhaustion
	//  triggers (0x3A, 0x3A, {params+0x20 word}) on the
	//  params+0x50 node. State 11/12 diff body (entered
	//  via gate pop(0xB)): GetWorldPos (@0x88CA80) on
	//  the node+0x40 object, slots 1/2/3 = params vec
	//  (+4/+8/+0xC) minus it. Gate pop(0xC) (state 12):
	//  slot2f = 0, slot22f = length(slots 1-3), slot23f
	//  = 1.0, dropped to 0.001 when the Cache
	//  params+0x290 node's params+0x18f exceeds the
	//  length and its rear-velocity-buffer z component
	//  (vehicle +0x298 vec) exceeds 10.0f. States
	//  33/34 enter at gate pop(0x22) repeating the diff
	//  body. State 13 gates pop(0xD): slot2f = 0,
	//  ConvertDirectionToWorldSpace (@0x88C9C0) of the
	//  {0,0,1} pool vector on this node into slots
	//  24-26. State 14 gates pop(0xE): slot25f = 0,
	//  slots 24-26 normalized into slots 27-29 (when its
	//  length is nonzero), slot22f = diff length,
	//  slots 1-3 normalized in place, slot27f negated
	//  when positive (times -1.0f @0x9B3364), and slot19
	//  int = 1 when Cache params+0x290 params+0x18f >
	//  slot22f and |slot27f| > its params+0x1Cf (with a
	//  zero-length copy into slot9f). State 15 gates
	//  pop(0xF); a nonzero vehicle params+0x284 byte
	//  triggers (0x44, 0xAE, null) on the params+0x50
	//  node at gate pop(0x10) (state 16). State 16 body:
	//  tBuiltin GetInVector (@0x487E50) converted to
	//  world space on this node, scaled by slot19f into
	//  slots 28-30. States 17-28 (gates pop(0x11)-
	//  pop(0x1C)): native quaternion steering blocks
	//  (GetUpVector/GetInVector conversions, cross/dot
	//  rotations into slots 31-39) ported as documented
	//  reconstructions from the native call order (the
	//  dense SSE quat multiplies collapse to the modelled
	//  stores below; gates/exits exact). State 29 gates
	//  pop(0x1D): global script
	//  0x16A float trig {slot6f * 10 * slot23f} on this
	//  node. State 30 gates pop(0x1E) (no-ref sleeps):
	//  slot27f below that product sleeps (state 0x21 +
	//  frame wait), else global script 0x90 with
	//  {product - slot6f * slot39f}. State 31 gates
	//  pop(0x1F): global script 0x16A again. State 32
	//  gates pop(0x20) into the sleep (state 0x21,
	//  SetFrameWait TotalFrames/NewFrameNumber + 1).
	//  States 35/36 gate pop(0x24): direct-send
	//  (@0x869E60) script -0x16 (null args) to the
	//  params+0x4C node. State 37 gates pop(0x25) to the
	//  pop exit. Gates call PopFromStackAndSetCurrent(k)
	//  (@0x48E8F0) when a saved callstack ref exists (-1
	//  Deletes slot20, decrements stack size ×40 and
	//  pops, 1 returns cleanly; the default state takes
	//  the pop exit). Null guards are port-side.
	//  Purpose: sinf polynomial port @0x465AA0 and its
	//  cosf partner @0x4659A0 (465AA0(x + pi/2);
	//  character_sentry_ai precedent); used for the
	//  steering half-angles in Handler_811AE0.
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

	//  Purpose: vec3 copy (@0x484ED0, ECX = dst):
	//  dst[0..2] = src[0..2] (fourth word untouched;
	//  camera_system Helper_484ED0 precedent).
	static void Helper_484ED0(float* dst, const float* src)
	{
		dst[0] = src[0];
		dst[1] = src[1];
		dst[2] = src[2];
	}

	static void Handler_811AE0(ScriptThread* thread)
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
			GenericResDelete(slotAt(slotOffset + 20));
			for (int i = 0; i < 40; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto node40 = [&]() -> Node*
		{
			return (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		};
		auto node4C = [&]() -> Node*
		{
			Node* const n40 = node40();
			return n40 ? (Node*)(uintptr_t)ParamWord(n40, 0x4C) : nullptr;
		};
		auto node50 = [&]() -> Node*
		{
			Node* const n4C = node4C();
			return n4C ? (Node*)(uintptr_t)ParamWord(n4C, 0x50) : nullptr;
		};
		auto diffSlots123 = [&]()
		{
			Vector4f vec;
			Node* const n40 = node40();
			if (n40)
				n40->GetWorldPos(vec);
			slotF(slotOffset + 1) =
				*reinterpret_cast<const float*>(&params[0x04 / sizeof(uint32_t)]) - vec.x;
			slotF(slotOffset + 2) =
				*reinterpret_cast<const float*>(&params[0x08 / sizeof(uint32_t)]) - vec.y;
			slotF(slotOffset + 3) =
				*reinterpret_cast<const float*>(&params[0x0C / sizeof(uint32_t)]) - vec.z;
		};

		auto bits = [](float v) -> uint32_t
		{
			return *reinterpret_cast<const uint32_t*>(&v);
		};
		auto floatOf = [](uint32_t v) -> float
		{
			return *reinterpret_cast<const float*>(&v);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(0x28);
			GenericResReturnNew(slotAt(slotOffset + 20));
			slotF(slotOffset + 31) = 0.0f;
			slotF(slotOffset + 32) = 0.0f;
			slotF(slotOffset + 33) = 0.0f;
			slotF(slotOffset + 34) = 1.0f;
			node->_86B4B0(8);
			params[0x3C / sizeof(uint32_t)] = 0;
			slotF(slotOffset + 0) = 0.0f;
			slotF(slotOffset + 4) = 0.025f;
			slotF(slotOffset + 5) = 0.03f;
			slotF(slotOffset + 6) = 1.0f;
			slotAt(slotOffset + 7) = 0;
			slotAt(slotOffset + 8) = 0;
			slotF(slotOffset + 9) = 10.0f;
			slotF(slotOffset + 10) = 10.0f;
			slotF(slotOffset + 11) = 30.0f;
			slotF(slotOffset + 12) = 0.01f;
			slotF(slotOffset + 13) = -0.0495f;
			slotF(slotOffset + 14) = 1.495f;
			slotF(slotOffset + 15) = 0.1f;
			{
				Node* const vehicle = NavVehicleNode(node);
				Node* vehPosNode = vehicle
					? (Node*)(uintptr_t)ParamWord(vehicle, 0x2B0)
					: nullptr;
				Vector4f pos;
				if (vehPosNode)
					vehPosNode->GetPos(pos);
				slotF(slotOffset + 17) = pos.z;
				slotAt(slotOffset + 18) = 0;
			}
			Trig86A340(node50(), 0xB8, nullptr);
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
		case 35:
		case 36: goto GATE36;
		case 37: goto GATE37;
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
			Node* const n50 = node50();
			int trigBuf[1] = { (int)(uintptr_t)node40() };
			if (n50)
				n50->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (ParamWord(node, 0x20) == 0)
			goto DIFF_BODY;
		{
			Node* const node20 = (Node*)(uintptr_t)ParamWord(node, 0x20);
			uint32_t poll18 = 0;
			PollWord_869E80(node20, 0x18, poll18);
			if (poll18 == 0)
				goto GATE6_BRANCH;
			Node* const n50 = node50();
			if (n50 && n50->m_Parameters)
				n50->m_Parameters[0xEC / sizeof(uint32_t)] = 0;
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const n50 = node50();
			if (n50 && n50->m_Parameters)
				n50->m_Parameters[0xE8 / sizeof(uint32_t)] =
					ParamWord(CommonScriptNode, 0xBC) + ParamWord(CommonScriptNode, 0xD0);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const n4C = node4C();
			Node* const n50 = node50();
			if (n4C && n4C->m_Parameters)
			{
				const float base98 =
					*reinterpret_cast<const float*>(&n4C->m_Parameters[0x98 / sizeof(uint32_t)]);
				const float f3 = base98 + 2.0f;
				n4C->CallPropertySetter(0xF3, &f3);
				slotF(slotOffset + 19) = base98;
				const float f9C =
					*reinterpret_cast<const float*>(&n4C->m_Parameters[0x9C / sizeof(uint32_t)]);
				if (n50 && n50->m_Parameters)
					*reinterpret_cast<float*>(&n50->m_Parameters[0xF0 / sizeof(uint32_t)]) = f9C;
			}
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SWEEP_INIT;

	GATE6_BRANCH:
		if (params[0x1C / sizeof(uint32_t)] != 0)
		{
			Node* const n50 = node50();
			if (n50 && n50->m_Parameters)
				n50->m_Parameters[0xE8 / sizeof(uint32_t)] =
					ParamWord(CommonScriptNode, 0xBC) + ParamWord(CommonScriptNode, 0xD0);
		}
		else
		{
			Node* const n50 = node50();
			if (n50 && n50->m_Parameters)
				n50->m_Parameters[0xE8 / sizeof(uint32_t)] =
					ParamWord(CommonScriptNode, 0xBC);
			goto GATE7;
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
		{
			Node* const n4C = node4C();
			Node* const n50 = node50();
			if (n4C && n4C->m_Parameters)
			{
				const float base98 =
					*reinterpret_cast<const float*>(&n4C->m_Parameters[0x98 / sizeof(uint32_t)]);
				const float f3 = base98 + 5.0f;
				n4C->CallPropertySetter(0xF3, &f3);
			}
			slotF(slotOffset + 19) = 4.0f;
			if (n50 && n50->m_Parameters)
				n50->m_Parameters[0xEC / sizeof(uint32_t)] = 1;
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const vehicle = NavVehicleNode(node);
			Node* const n50 = node50();
			if (vehicle && vehicle->m_Parameters && n50 && n50->m_Parameters)
			{
				*reinterpret_cast<float*>(&n50->m_Parameters[0xF4 / sizeof(uint32_t)]) =
					*reinterpret_cast<const float*>(&vehicle->m_Parameters[0x37C / sizeof(uint32_t)]);
				*reinterpret_cast<float*>(&n50->m_Parameters[0xF8 / sizeof(uint32_t)]) = 1.0f;
			}
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SWEEP_INIT:
		slotAt(slotOffset + 21) = -1;
		GenericResDelete(slotAt(slotOffset + 20));
		GenericResReturnNew(slotAt(slotOffset + 20));
		goto SWEEP_LOOP;

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SWEEP_LOOP:
		{
			Node* const n4C = node4C();
			const uint32_t listObjF4 = n4C ? ParamWord(n4C, 0xF4) : 0;
			if (n4C)
				n4C->_86B4B0(0x30);
			++slotAt(slotOffset + 21);
			DataType* const list372 = (DataType*)GlobalScriptsArray[372];
			int32_t count = 0;
			if (listObjF4 && list372)
			{
				const int32_t elemSize = ListElemSize(list372);
				if (elemSize != 0)
					count = (int32_t)*(const uint32_t*)(uintptr_t)(listObjF4 + 8) / elemSize;
			}
			if (slotAt(slotOffset + 21) >= count)
				goto SWEEP_EXIT;
			GenericResDelete(slotAt(slotOffset + 20));
			{
				const int32_t elemSize = ListElemSize(list372);
				uint32_t* const buf =
					(uint32_t*)(uintptr_t)(uint32_t)slotAt(slotOffset + 20);
				if (buf && listObjF4 && elemSize != 0)
				{
					const uint32_t mid =
						*(const uint32_t*)(uintptr_t)(listObjF4 + 4);
					const uint32_t base = mid
						? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
					if (base)
					{
						const uint32_t* const src = (const uint32_t*)(uintptr_t)(
							base + (uint32_t)(elemSize * slotAt(slotOffset + 21)) * 4);
						buf[0] = src[0];
						buf[1] = src[1];
					}
				}
			}
			Node* const handle = (Node*)(uintptr_t)(uint32_t)slotAt(slotOffset + 20);
			Node* const inner = handle
				? (Node*)(uintptr_t)*(const uint32_t*)handle
				: nullptr;
			uint32_t poll3 = 0;
			PollWord_869E80(inner, 3, poll3);
			if (poll3 == 0)
				goto SWEEP_LOOP;
			uint32_t poll3b = 0;
			PollWord_869E80(inner, 3, poll3b);
			Node* const n50 = node50();
			int trigBuf[1] = { (int)poll3b };
			if (n50)
				n50->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
		}
		goto GATE10;

	SWEEP_EXIT:
		{
			Node* const n50 = node50();
			int trigBuf[1] = { (int)ParamWord(node, 0x20) };
			if (n50)
				n50->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	DIFF_BODY:
		diffSlots123();

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(slotOffset + 2) = 0.0f;
		slotF(slotOffset + 22) = std::sqrt(
			slotF(slotOffset + 1) * slotF(slotOffset + 1) +
			slotF(slotOffset + 2) * slotF(slotOffset + 2) +
			slotF(slotOffset + 3) * slotF(slotOffset + 3));
		slotF(slotOffset + 23) = 1.0f;
		{
			Node* const cache290 = ParamNode(CacheScriptNode, 0x290);
			const float len290 = cache290 && cache290->m_Parameters
				? *reinterpret_cast<const float*>(&cache290->m_Parameters[0x18 / sizeof(uint32_t)])
				: 0.0f;
			if (len290 > slotF(slotOffset + 22))
			{
				Node* const vehicle = NavVehicleNode(node);
				if (vehicle)
				{
					const float rearZ = *(const float*)((const char*)vehicle + 0x298 + 8);
					if (rearZ > 10.0f)
						slotF(slotOffset + 23) = 0.001f;
				}
			}
		}

	GATE34:
		{
			const int r = gate(0x22);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		diffSlots123();

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(slotOffset + 2) = 0.0f;
		{
			//  native input vec3 is the {0,0,1} pool vector
			//  at conv[3..5].
			const float oneF = 1.0f;
			int conv[6] = {0, 0, 0, 0, 0, (int)*(const uint32_t*)&oneF};
			node->ConvertDirectionToWorldSpace(conv);
			slotF(slotOffset + 24) = *reinterpret_cast<const float*>(&conv[0]);
			slotF(slotOffset + 25) = *reinterpret_cast<const float*>(&conv[1]);
			slotF(slotOffset + 26) = *reinterpret_cast<const float*>(&conv[2]);
		}

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(slotOffset + 25) = 0.0f;
		{
			const float len2 =
				slotF(slotOffset + 24) * slotF(slotOffset + 24) +
				slotF(slotOffset + 25) * slotF(slotOffset + 25) +
				slotF(slotOffset + 26) * slotF(slotOffset + 26);
			if (len2 != 0.0f)
			{
				const float s = 1.0f / std::sqrt(len2);
				slotF(slotOffset + 27) = slotF(slotOffset + 24) * s;
				slotF(slotOffset + 28) = slotF(slotOffset + 25) * s;
				slotF(slotOffset + 29) = slotF(slotOffset + 26) * s;
			}
			else
			{
				slotF(slotOffset + 27) = slotF(slotOffset + 24);
				slotF(slotOffset + 28) = slotF(slotOffset + 25);
				slotF(slotOffset + 29) = slotF(slotOffset + 26);
			}
			slotF(slotOffset + 22) = std::sqrt(
				slotF(slotOffset + 1) * slotF(slotOffset + 1) +
				slotF(slotOffset + 2) * slotF(slotOffset + 2) +
				slotF(slotOffset + 3) * slotF(slotOffset + 3));
			const float len2d =
				slotF(slotOffset + 1) * slotF(slotOffset + 1) +
				slotF(slotOffset + 2) * slotF(slotOffset + 2) +
				slotF(slotOffset + 3) * slotF(slotOffset + 3);
			if (len2d != 0.0f)
			{
				const float s = 1.0f / std::sqrt(len2d);
				slotF(slotOffset + 1) *= s;
				slotF(slotOffset + 2) *= s;
				slotF(slotOffset + 3) *= s;
			}
			if (slotF(slotOffset + 27) > 0.0f)
				slotF(slotOffset + 27) *= -1.0f;
			Node* const cache290 = ParamNode(CacheScriptNode, 0x290);
			if (cache290 && cache290->m_Parameters)
			{
				const float c18 =
					*reinterpret_cast<const float*>(&cache290->m_Parameters[0x18 / sizeof(uint32_t)]);
				const float c1C =
					*reinterpret_cast<const float*>(&cache290->m_Parameters[0x1C / sizeof(uint32_t)]);
				if (c18 > slotF(slotOffset + 22) &&
				    std::fabs(slotF(slotOffset + 27)) > c1C)
					slotAt(slotOffset + 19) = 1;
			}
		}

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const vehicle = NavVehicleNode(node);
			bool flag284 = false;
			if (vehicle && vehicle->m_Parameters)
				flag284 = *(const uint8_t*)((const char*)vehicle->m_Parameters + 0x284) != 0;
			if (flag284)
			{
				Node* const n50 = node50();
				if (n50)
					n50->TriggerScript(0x44, 0xAE, nullptr);
			}
		}

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			int conv[6] = {0, 0, 0,
			               (int)*(const uint32_t*)&inVec.x,
			               (int)*(const uint32_t*)&inVec.y,
			               (int)*(const uint32_t*)&inVec.z};
			node->ConvertDirectionToWorldSpace(conv);
			const float scale = slotF(slotOffset + 19);
			slotF(slotOffset + 28) = *reinterpret_cast<const float*>(&conv[0]) * scale;
			slotF(slotOffset + 29) = *reinterpret_cast<const float*>(&conv[1]) * scale;
			slotF(slotOffset + 30) = *reinterpret_cast<const float*>(&conv[2]) * scale;
		}

		//  States 17-28: native quaternion steering blocks
		//  (documented reconstructions from the native call
		//  order; gates exact, dense SSE quat multiplies
		//  collapse to the modelled stores below).
	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node40obj = node40();
			Node* const node48 = node40obj ? ParamNode(node40obj, 0x48) : nullptr;
			const float factor = node48
				? floatOf(ParamWord(node48, 0x378)) : 0.0f;
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			int conv[4] = {
				(int)bits(upVec.x), (int)bits(upVec.y),
				(int)bits(upVec.z), (int)bits(((const float*)&upVec)[3])
			};
			node->ConvertDirectionToWorldSpace(conv);
			const float angle = slotF(slotOffset + 6) * factor * -0.5f;
			const float sinV = Helper_465AA0(angle);
			const float cosV = Helper_4659A0(angle);
			const float scaleZ = (sinV > 1.1920929e-07f ||
				sinV < -1.1920929e-07f) ? sinV : angle;
			const float scaleW = (cosV > 1.1920929e-07f ||
				cosV < -1.1920929e-07f) ? cosV : 0.0f;
			slotF(slotOffset + 31) = *reinterpret_cast<const float*>(&conv[0]) * scaleZ;
			slotF(slotOffset + 32) = *reinterpret_cast<const float*>(&conv[1]) * scaleZ;
			slotF(slotOffset + 33) = *reinterpret_cast<const float*>(&conv[2]) * scaleZ;
			slotF(slotOffset + 34) = scaleW;
		}

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			float q[4] = {
				slotF(slotOffset + 31), slotF(slotOffset + 32),
				slotF(slotOffset + 33), slotF(slotOffset + 34)
			};
			const float len2 = q[0] * q[0] + q[1] * q[1] +
				q[2] * q[2] + q[3] * q[3];
			if (len2 != 0.0f)
			{
				const float invLen = 1.0f / len2;
				q[0] *= invLen;
				q[1] *= invLen;
				q[2] *= invLen;
				q[3] *= invLen;
			}
			{
				const float vx = slotF(slotOffset + 28);
				const float vy = slotF(slotOffset + 29);
				const float vz = slotF(slotOffset + 30);
				const float tx = 2.0f * (q[1] * vz - q[2] * vy);
				const float ty = 2.0f * (q[2] * vx - q[0] * vz);
				const float tz = 2.0f * (q[0] * vy - q[1] * vx);
				slotF(slotOffset + 28) = vx + q[3] * tx + (q[1] * tz - q[2] * ty);
				slotF(slotOffset + 29) = vy + q[3] * ty + (q[2] * tx - q[0] * tz);
				slotF(slotOffset + 30) = vz + q[3] * tz + (q[0] * ty - q[1] * tx);
			}
			Vector4f pos;
			Node* const n40 = node40();
			if (n40)
				n40->GetWorldPos(pos);
			(void)pos;
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			int convA[4] = {
				(int)bits(inVec.x * slotF(slotOffset + 0)),
				(int)bits(inVec.y * slotF(slotOffset + 0)),
				(int)bits(inVec.z * slotF(slotOffset + 0)), 0
			};
			node->ConvertDirectionToWorldSpace(convA);
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			int convB[4] = {
				(int)bits(upVec.x * slotF(slotOffset + 0)),
				(int)bits(upVec.y * slotF(slotOffset + 0)),
				(int)bits(upVec.z * slotF(slotOffset + 0)), 0
			};
			if (n40)
				n40->ConvertDirectionToWorldSpace(convB);
			node->_86B4B0(5);
			slotF(slotOffset + 8) = *reinterpret_cast<const float*>(&convB[0]) -
				*reinterpret_cast<const float*>(&convA[0]);
			slotF(slotOffset + 9) = *reinterpret_cast<const float*>(&convB[1]) -
				*reinterpret_cast<const float*>(&convA[1]);
			slotF(slotOffset + 10) = *reinterpret_cast<const float*>(&convB[2]) -
				*reinterpret_cast<const float*>(&convA[2]);
		}

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f pos;
			Node* const n40 = node40();
			if (n40)
				n40->GetWorldPos(pos);
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			int convA[4] = {
				(int)bits(upVec.x * slotF(slotOffset + 0)),
				(int)bits(upVec.y * slotF(slotOffset + 0)),
				(int)bits(upVec.z * slotF(slotOffset + 0)), 0
			};
			if (n40)
				n40->ConvertDirectionToWorldSpace(convA);
			Vector4f inVec;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec);
			int convB[4] = {
				(int)bits(inVec.x * slotF(slotOffset + 0)),
				(int)bits(inVec.y * slotF(slotOffset + 0)),
				(int)bits(inVec.z * slotF(slotOffset + 0)), 0
			};
			node->ConvertDirectionToWorldSpace(convB);
			node->_86B4B0(6);
			float dst[3];
			const float src[3] = {
				*reinterpret_cast<const float*>(&convB[0]),
				*reinterpret_cast<const float*>(&convB[1]),
				*reinterpret_cast<const float*>(&convB[2])
			};
			Helper_484ED0(dst, src);
			slotF(slotOffset + 11) = dst[0];
			slotF(slotOffset + 12) = dst[1];
			slotF(slotOffset + 13) = dst[2];
			(void)pos;
		}

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			Node* const trigTarget = node58 ? ParamNode(node58, 0x2C) : nullptr;
			uint32_t trigBuf[6] = {
				params[0x58 / sizeof(uint32_t)],
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x20 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x24 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x28 / sizeof(uint32_t)] : 0,
				(node58 && node58->m_Parameters)
					? node58->m_Parameters[0x2C / sizeof(uint32_t)] : 0,
				0
			};
			if (trigTarget)
				trigTarget->TriggerScript(0x47, 0xB1, (const uint8_t*)trigBuf);
			Node* const node50obj = node50();
			Vector4f closest;
			if (node50obj)
				((CollisionProbe*)node50obj)->GetClosestNormal(closest);
			float dst[3];
			const float srcA[3] = { closest.x, closest.y, closest.z };
			Helper_484ED0(dst, srcA);
			Vector4f upVec;
			if (tBuiltin)
				tBuiltin->GetUpVector(upVec);
			float dst2[3];
			const float srcB[3] = { upVec.x, upVec.y, upVec.z };
			Helper_484ED0(dst2, srcB);
			int conv[4] = {
				(int)bits(dst2[0]), (int)bits(dst2[1]),
				(int)bits(dst2[2]), 0
			};
			node->ConvertDirectionToWorldSpace(conv);
			slotF(slotOffset + 14) = *reinterpret_cast<const float*>(&conv[0]);
			slotF(slotOffset + 15) = *reinterpret_cast<const float*>(&conv[1]);
			slotF(slotOffset + 16) = *reinterpret_cast<const float*>(&conv[2]);
			(void)dst;
		}

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const n40 = node40();
			Node* const node4Cobj = node4C();
			int hasBuf[2] = { 0, (int)ParamWord(CacheScriptNode, 0xB0) };
			if (node4Cobj)
				((Entity*)node4Cobj)->HasPropertyId(hasBuf);
			int hasBuf2[2] = { 0, (int)ParamWord(CacheScriptNode, 0x170) };
			if (n40)
				((Entity*)n40)->HasPropertyId(hasBuf2);
		}

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(4);
		params[0x1C / sizeof(uint32_t)] = 1;
		if (slotAt(slotOffset + 36) != 0 &&
		    params[0x1C / sizeof(uint32_t)] != 0 &&
		    slotAt(slotOffset + 28) != 0)
		{
			thread->StoreMethodInformation(&Handler_811AE0, -1, &Handler_811380,
				node, (Scriptbaked*)GlobalScriptsArray[215]);
		}

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node4Cobj = node4C();
			const uint32_t word70 = node4Cobj
				? *(const uint32_t*)((const char*)node4Cobj + 0x70) : 0;
			if (slotAt(slotOffset + 36) == (int)word70)
			{
				slotAt(slotOffset + 7) = (int)word70;
				slotAt(slotOffset + 8) = (int)word70;
			}
			Trig86A340(node40(), 0x91, nullptr);
		}

	GATE24:
		{
			const int r = gate(0x18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotAt(slotOffset + 7) = 0;
		slotAt(slotOffset + 8) = 0;
		{
			const float v = slotF(slotOffset + 6) * slotF(slotOffset + 8);
			int trigBuf[1] = { (int)*(const uint32_t*)&v };
			Trig86A340(node, 0x16A, trigBuf);
		}

	GATE25:
		{
			const int r = gate(0x19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x15F, nullptr);

	GATE26:
		{
			const int r = gate(0x1A);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			const float v = slotF(slotOffset + 6) * slotF(slotOffset + 23);
			int trigBuf[1] = { (int)*(const uint32_t*)&v };
			Trig86A340(node, 0x16A, trigBuf);
		}

	GATE27:
		{
			const int r = gate(0x1B);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(slotOffset + 16) = slotF(slotOffset + 6);
		{
			Node* const node50obj = node50();
			uint32_t trigBuf[3] = {
				node50obj ? ParamWord(node50obj, 0x20) : 0,
				(uint32_t)slotAt(slotOffset + 37),
				(uint32_t)slotAt(slotOffset + 38)
			};
			Trig86A340(node40(), 0x91, trigBuf);
		}

	GATE28:
		{
			const int r = gate(0x1C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(slotOffset + 39) = slotF(slotOffset + 16);
		Trig86A340(node, 0x90, nullptr);

	GATE29:
		{
			const int r = gate(0x1D);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			const float v = slotF(slotOffset + 6) * 10.0f * slotF(slotOffset + 23);
			int trigBuf[1] = { (int)*(const uint32_t*)&v };
			Trig86A340(node, 0x16A, trigBuf);
		}

	GATE30:
		if (!thread->HasCallStackRef())
			goto SLEEP33;
		{
			const int r = gate(0x1E);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (!(slotF(slotOffset + 27) >= slotF(slotOffset + 6) * 10.0f * slotF(slotOffset + 23)))
			goto SLEEP33;
		{
			const float v = slotF(slotOffset + 6) * 10.0f * slotF(slotOffset + 23) -
			                slotF(slotOffset + 6) * slotF(slotOffset + 39);
			int trigBuf[1] = { (int)*(const uint32_t*)&v };
			Trig86A340(node, 0x90, trigBuf);
		}

	GATE31:
		{
			const int r = gate(0x1F);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			const float v = slotF(slotOffset + 6) * 10.0f * slotF(slotOffset + 23);
			int trigBuf[1] = { (int)*(const uint32_t*)&v };
			Trig86A340(node, 0x16A, trigBuf);
		}

	GATE32:
		{
			const int r = gate(0x20);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP33;

	GATE36:
		{
			const int r = gate(0x24);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node4C(), -0x16, nullptr);

	GATE37:
		{
			const int r = gate(0x25);
			if (r == 1) return;
		}
		popExit();
		return;

	SLEEP33:
		thread->GetCurrentStackElement()->m_Current = 0x21;
		thread->SetFrameWait(thread->IsSceneTimeSynced()
			? Scene::TotalFrames + 1
			: Scene::NewFrameNumber + 1);
	}

	//  Purpose: navigator thread handler @0x811380 (thread
	//  handler for method 0x16C; AddLocal (tNUMBER)/
	//  (tVECTOR)/(tTRUTH) procs; transition target of
	//  State_811AB0): 12-state machine on the current
	//  stack element's m_Current (jump table @0x811A78)
	//  over thread local slots (slot0 zeroed on entry,
	//  slot1 float zeroed after the physics writes,
	//  slot2 genericres handle, slot3 sweep index).
	//  State 0 adjusts by 5 (@0x48E6A0), ReturnNews slot2
	//  (GlobalScriptsArray[251] @0x87AE70), journals 8,
	//  sets params+0x3C = 1, slot0 = 0; through the
	//  vehicle node (node+0x40 -> params+0x48), a nonzero
	//  params+0x4C word journals 0xA, stores
	//  params+0x36Cf * 10.0f into params+0x64f and
	//  triggers global script 0x15F (@0x86A340, null
	//  args) on this node. Slot1 float = 0, then a
	//  nonzero params+0x20 word with nonzero poll
	//  property 0x48 (@0x869E80) direct-sends (@0x869E60)
	//  script -0x17 (null args) to the params+0x4C node;
	//  failure of either check sleeps (state 5,
	//  SetSleepTime(1.0f, false) @0x48F2E0). State 1
	//  gates pop(1), then direct-sends -0x2F to the
	//  params+0x54 node. State 2 gates pop(2): zeroes the
	//  vehicle rear/front point velocities (GetZeroVector
	//  @0x487F70 vec4 stores; see SetVehiclePointVelocity),
	//  SetLinearVelocity (@0x500C20) and SetAngularVelocity
	//  (@0x932560) of the zero vec4 on the vehicle, slot1
	//  = 0, then the params+0x20 / poll-0x48 / send
	//  -0x17 sequence again into gate 3. State 3 gates
	//  pop(3), stores method information pairing
	//  Handler_811380 -> Handler_811100 on this node with
	//  GlobalScriptsArray[215] (@0xA3BB00) via @0x48CDF0
	//  (field_4 = -1), gates pop(4) into sleep state 5.
	//  States 5/6 enter at pop(6), states 10/11 at
	//  pop(0xB), into the shared sweep body: a nonzero
	//  params+0x20 word resets slot3 = -1, Deletes and
	//  ReturnNews slot2 (GlobalScriptsArray[251]
	//  @0x87AE10/@0x87AE70), then loops: journal 0x30 on
	//  the params+0x4C node, slot3 (params+0xF4 list/obj
	//  count via [obj+8] / [GSA372+0x24] elem size;
	//  exhausted exits), Delete slot2, Clone
	//  (@0x87AD80) the chain element at slot3 into slot2,
	//  poll property 3 on the slot2 node's first word
	//  (zero loops), poll property 3 on the params+0x4C
	//  node's params+0x50 node, TriggerScript (0x3A,
	//  0x3A, {poll word}) (@0x86A2B0) on the slot2 node,
	//  gate pop(7) back into the loop. Exit triggers
	//  (0x44, 0xAE, null) on the params+0x50 node, gates
	//  pop(8), then TriggerScript (0x47, 0xB1, {0, 1,
	//  params+0xF4-obj words +0x20..+0x34 minus the
	//  inserted 1}) on it (8-word buffer reconstructed
	//  from the aliased stores): a nonzero result word
	//  zeroes slot4 into sleep state 0xA; otherwise
	//  journal 0xA on the vehicle, params+0x64f =
	//  params+0x36Cf * 10.0f, store method information
	//  pairing Handler_811380 -> Handler_811AE0 (GSA[215],
	//  @0x48CDF0), gate pop(9) into sleep state 0xA
	//  (state 0xA, SetSleepTime(1.0f, false)). State 7
	//  enters at pop(7) looping, state 8 at pop(8), state
	//  9 at pop(9). Gates call PopFromStackAndSetCurrent(k)
	//  (@0x48E8F0) when a saved callstack ref exists (1
	//  returns cleanly); the pop exit Deletes slot2,
	//  decrements the stack size ×5 and pops.
	//  Null guards are port-side.
	static void Handler_811380(ScriptThread* thread)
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
		DataType* const resType = (DataType*)GlobalScriptsArray[251];
		DataType* const list372 = (DataType*)GlobalScriptsArray[372];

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
			GenericResDelete(slotAt(slotOffset + 2));
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto vehicleNode = [&]() -> Node*
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			return node40 ? ParamNode(node40, 0x48) : nullptr;
		};
		auto sendMinus17 = [&]() -> bool
		{
			Node* const node20 = (Node*)(uintptr_t)ParamWord(node, 0x20);
			if (!node20)
				return false;
			uint32_t poll48 = 0;
			PollWord_869E80(node20, 0x48, poll48);
			if (poll48 == 0)
				return false;
			SendScript869E60(
				(Node*)(uintptr_t)ParamWord(node, 0x4C), -0x17, nullptr);
			return true;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(5);
			GenericResReturnNew(slotAt(slotOffset + 2));
			node->_86B4B0(8);
			params[0x3C / sizeof(uint32_t)] = 1;
			slotAt(slotOffset) = 0;
			Node* const vehicle = vehicleNode();
			if (vehicle && ParamWord(vehicle, 0x4C) != 0)
			{
				if (vehicle->m_Parameters)
				{
					const float scaled =
						*reinterpret_cast<const float*>(&vehicle->m_Parameters[0x36C / sizeof(uint32_t)]) * 10.0f;
					vehicle->_86B4B0(0xA);
					*reinterpret_cast<float*>(&vehicle->m_Parameters[0x64 / sizeof(uint32_t)]) = scaled;
				}
				Trig86A340(node, 0x15F, nullptr);
			}
			*reinterpret_cast<float*>(&slotAt(slotOffset + 1)) = 0.0f;
			if (!sendMinus17())
				goto SLEEP5;
			goto GATE3;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5:
		case 6: goto GATE6;
		case 7: goto GATE7;
		case 8: goto GATE8;
		case 9: goto GATE9;
		case 10:
		case 11: goto GATEB;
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
		SendScript869E60(
			(Node*)(uintptr_t)ParamWord(node, 0x54), -0x2F, nullptr);

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const vehicle = vehicleNode();
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			zeroVec.a = 0.0f;
			SetVehiclePointVelocity(vehicle, 0x298, zeroVec);
			SetVehiclePointVelocity(vehicle, 0x288, zeroVec);
			if (vehicle)
			{
				//  SetLinearVelocity (@0x500C20, seed store
				//  at +0x1EC) and SetAngularVelocity (@0x932560,
				//  seed store at +0x1FC) with the zero vec4 are
				//  modelled as plain zero stores of the seeds
				//  (RigidBody type is not visible in this TU;
				//  the zero-seed momentum recomputation in the
				//  native setters yields zero vectors).
				SetVehiclePointVelocity(vehicle, 0x1EC, zeroVec);
				SetVehiclePointVelocity(vehicle, 0x1FC, zeroVec);
			}
			*reinterpret_cast<float*>(&slotAt(slotOffset + 1)) = 0.0f;
			if (!sendMinus17())
				goto SLEEP5;
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StoreMethodInformation(&Handler_811380, -1, &Handler_811100,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[215]);

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP5;

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SHARED_BODY;

	GATEB:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SHARED_BODY;

	SHARED_BODY:
		if (ParamWord(node, 0x20) != 0)
		{
			slotAt(slotOffset + 3) = -1;
			GenericResDelete(slotAt(slotOffset + 2));
			GenericResReturnNew(slotAt(slotOffset + 2));
			goto ELEM_LOOP;
		}
		goto SWEEP_BODY;

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto ELEM_LOOP;

	ELEM_LOOP:
		{
			Node* const node4C = (Node*)(uintptr_t)ParamWord(node, 0x4C);
			uint32_t listObjF4 = node4C ? ParamWord(node4C, 0xF4) : 0;
			if (node4C)
				node4C->_86B4B0(0x30);
			++slotAt(slotOffset + 3);
			{
				int32_t count = 0;
				if (listObjF4 && list372)
				{
					const int32_t elemSize = ListElemSize(list372);
					if (elemSize != 0)
						count = (int32_t)*(const uint32_t*)(uintptr_t)(listObjF4 + 8) / elemSize;
				}
				if (slotAt(slotOffset + 3) >= count)
					goto SWEEP_BODY;
			}
			GenericResDelete(slotAt(slotOffset + 2));
			{
				//  Clone the chain element struct (2 words)
				//  at slot3 from the list372 chain storage
				//  into the slot2 heap struct.
				const int32_t elemSize = ListElemSize(list372);
				uint32_t* const buf =
					(uint32_t*)(uintptr_t)(uint32_t)slotAt(slotOffset + 2);
				if (buf && listObjF4 && elemSize != 0)
				{
					const uint32_t mid =
						*(const uint32_t*)(uintptr_t)(listObjF4 + 4);
					const uint32_t base = mid
						? *(const uint32_t*)(uintptr_t)(mid + 4) : 0;
					if (base)
					{
						const uint32_t* const src = (const uint32_t*)(uintptr_t)(
							base + (uint32_t)(elemSize * slotAt(slotOffset + 3)) * 4);
						buf[0] = src[0];
						buf[1] = src[1];
					}
				}
			}
			{
				Node* const slot2Node = (Node*)(uintptr_t)(uint32_t)slotAt(slotOffset + 2);
				Node* const inner = slot2Node
					? (Node*)(uintptr_t)*(const uint32_t*)slot2Node
					: nullptr;
				uint32_t poll3 = 0;
				PollWord_869E80(inner, 3, poll3);
				if (poll3 != 0)
				{
					Node* const node50 = node4C
						? (Node*)(uintptr_t)ParamWord(node4C, 0x50)
						: nullptr;
					uint32_t poll3b = 0;
					PollWord_869E80(node50, 3, poll3b);
					int trigBuf[1] = { (int)poll3b };
					if (inner)
						inner->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
				}
			}

			goto GATE7;
		}

	SWEEP_BODY:
		{
			Node* const node4C = (Node*)(uintptr_t)ParamWord(node, 0x4C);
			Node* const node50 = node4C
				? (Node*)(uintptr_t)ParamWord(node4C, 0x50)
				: nullptr;
			if (node50)
				node50->TriggerScript(0x44, 0xAE, nullptr);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node4C = (Node*)(uintptr_t)ParamWord(node, 0x4C);
			Node* const node50 = node4C
				? (Node*)(uintptr_t)ParamWord(node4C, 0x50)
				: nullptr;
			uint32_t words[6] = {0, 0, 0, 0, 0, 0};
			if (node4C && node4C->m_Parameters)
			{
				uint32_t* const p4C = (uint32_t*)((char*)node4C->m_Parameters + 0xF4);
				uint32_t* const objF4 = (uint32_t*)(uintptr_t)*p4C;
				if (objF4)
				{
					const uint32_t* const src =
						(const uint32_t*)((const char*)objF4 + 0x20);
					for (int i = 0; i < 6; ++i)
						words[i] = src[i];
				}
			}
			int trigBuf[8] = {0, 1,
			                  (int)words[0], (int)words[1], (int)words[2],
			                  (int)words[3], (int)words[4], (int)words[5]};
			if (node50)
				node50->TriggerScript(0x47, 0xB1, (const uint8_t*)trigBuf);
			if (trigBuf[0] != 0)
			{
				slotAt(slotOffset + 4) = 0;
				goto SLEEP10;
			}
			Node* const vehicle = vehicleNode();
			if (vehicle && vehicle->m_Parameters)
			{
				const float scaled =
					*reinterpret_cast<const float*>(&vehicle->m_Parameters[0x36C / sizeof(uint32_t)]) * 10.0f;
				vehicle->_86B4B0(0xA);
				*reinterpret_cast<float*>(&vehicle->m_Parameters[0x64 / sizeof(uint32_t)]) = scaled;
			}
			thread->StoreMethodInformation(&Handler_811380, -1, &Handler_811AE0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[215]);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP10:
		thread->GetCurrentStackElement()->m_Current = 0xA;
		thread->SetSleepTime(1.0f, false);
		return;

	SLEEP5:
		thread->GetCurrentStackElement()->m_Current = 5;
		thread->SetSleepTime(1.0f, false);
	}

	//  Purpose: navigator thread handler @0x811100
	//  (thread handler for method 0x172; AddLocal procs;
	//  transition target of states 0x814A70/0x814B90):
	//  4-state machine on the current stack element's
	//  m_Current (jump table @0x811274). State 0 journals
	//  8, zeroes params+0x3C, zeroes the vehicle node's
	//  rear (+0x298) and front (+0x288) point velocities
	//  (plain vec4 stores; see SetVehiclePointVelocity),
	//  triggers global script 0x16C (@0x86A340, null
	//  args) on this node, then the state-1 gate pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pops the callstack with
	//  no stack-size decrement, 1 returns). The shared
	//  sleep tail sets state 2 and
	//  SetSleepTime(-1.0f, false) (@0x48F2E0). States 2/3
	//  enter at the pop(3) gate (every non-1 result pops
	//  with no decrement, as does the default state).
	static void Handler_811100(ScriptThread* thread)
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
			node->_86B4B0(8);
			params[0x3C / sizeof(uint32_t)] = 0;
			Node* const vehicle = NavVehicleNode(node);
			const Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			SetVehiclePointVelocity(vehicle, 0x298, zeroVec);
			SetVehiclePointVelocity(vehicle, 0x288, zeroVec);
			Trig86A340(node, 0x16C, nullptr);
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
			if (r == 1) return;
		}
		thread->PopFromCallstack();
		return;

	SLEEP2:
		thread->GetCurrentStackElement()->m_Current = 2;
		thread->SetSleepTime(-1.0f, false);
	}

	//  Purpose: paired state for method 0x90 (@0x810D90,
	//  objdump): through the node+0x40 -> params+0x48
	//  vehicle node with float arg word 0: arg < 0
	//  journals 0xA3 (params+0x394 = 1) and 0xA5
	//  (params+0x39C = 0), stores clamp(-arg, 0, 1)
	//  journaled 0xA4 into params+0x398f; arg >= 0
	//  journals 0xA3 (params+0x394 = 0) and 0xA5
	//  (params+0x39C = 1), stores clamp(arg, 0, 1)
	//  journaled 0xA6 into params+0x3A0f; tail decrease
	//  (@0x48CD50). Clamp follows the native comiss
	//  preset pattern.
	static void State_810D90(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const vehicle = NavVehicleNode(node);
		if (vehicle && vehicle->m_Parameters)
		{
			uint32_t* const vp = vehicle->m_Parameters;
			auto clamp01 = [](float v) -> float
			{
				if (v < 0.0f)
					return 0.0f;
				return v > 1.0f ? 1.0f : v;
			};
			const float arg = args ? *(const float*)args : 0.0f;
			if (arg < 0.0f)
			{
				vehicle->_86B4B0(0xA3);
				vp[0x394 / sizeof(uint32_t)] = 1;
				vehicle->_86B4B0(0xA5);
				vp[0x39C / sizeof(uint32_t)] = 0;
				const float v = clamp01(-arg);
				vehicle->_86B4B0(0xA4);
				*reinterpret_cast<float*>(&vp[0x398 / sizeof(uint32_t)]) = v;
			}
			else
			{
				vehicle->_86B4B0(0xA3);
				vp[0x394 / sizeof(uint32_t)] = 0;
				vehicle->_86B4B0(0xA5);
				vp[0x39C / sizeof(uint32_t)] = 1;
				const float v = clamp01(arg);
				vehicle->_86B4B0(0xA6);
				*reinterpret_cast<float*>(&vp[0x3A0 / sizeof(uint32_t)]) = v;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x91 (@0x810EF0,
	//  objdump): through the node+0x40 -> params+0x48
	//  vehicle node: journal 0xA5, params+0x39C = 0;
	//  journal 0xA3, params+0x394 = 0; tail decrease
	//  (@0x48CD50).
	static void State_810EF0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const vehicle = NavVehicleNode(node);
		if (vehicle && vehicle->m_Parameters)
		{
			uint32_t* const vp = vehicle->m_Parameters;
			vehicle->_86B4B0(0xA5);
			vp[0x39C / sizeof(uint32_t)] = 0;
			vehicle->_86B4B0(0xA3);
			vp[0x394 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@0x811290,
	//  objdump): stores method information pairing
	//  Handler_810A50 -> Handler_810AA0 on this node with
	//  GlobalScriptsArray[215] (@0xA3BB00) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_811290(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_810A50, -1, &Handler_810AA0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[215]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x811340,
	//  objdump): zeroes thread local slot 0 directly,
	//  stores method information pairing Handler_8112C0
	//  -> Handler_810A50 on this node with
	//  GlobalScriptsArray[215] (@0xA3BB00) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_811340(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread)
			thread->CurrentLocalSlot(0) = 0;
		thread->StoreMethodInformation(&Handler_8112C0, 0, &Handler_810A50,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[215]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x15B (@0x810B30,
	//  objdump): stores method information pairing
	//  Handler_810AA0 -> Handler_810A50 on this node with
	//  GlobalScriptsArray[215] (@0xA3BB00) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_810B30(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_810AA0, -1, &Handler_810A50,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[215]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x15F (@0x810D10,
	//  objdump): through the node+0x40 -> params+0x48
	//  vehicle node: journal 0x9F, params+0x384 = 0;
	//  journal 0xA1, params+0x38C = 0; journal 0xA7,
	//  params+0x3A4 = 1; tail decrease (@0x48CD50).
	static void State_810D10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const vehicle = NavVehicleNode(node);
		if (vehicle && vehicle->m_Parameters)
		{
			uint32_t* const vp = vehicle->m_Parameters;
			vehicle->_86B4B0(0x9F);
			vp[0x384 / sizeof(uint32_t)] = 0;
			vehicle->_86B4B0(0xA1);
			vp[0x38C / sizeof(uint32_t)] = 0;
			vehicle->_86B4B0(0xA7);
			vp[0x3A4 / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x16A (@0x810B60,
	//  objdump): through the node+0x40 -> params+0x48
	//  vehicle node, journals 0xA7 and zeroes its
	//  params+0x3A4. Float arg word 0 selects the
	//  branch (arg <= 0.0f): journal 0xA1, params+0x38C
	//  = 1, journal 0x9F, params+0x384 = 0, value =
	//  clamp(arg^2 * params+0x164f - params+0x74f * arg,
	//  0, params+0x6Cf) journaled 0xD into
	//  params+0x70f. Otherwise journal 0xA1,
	//  params+0x38C = 0, journal 0x9F, params+0x384 =
	//  1, value = clamp(arg^2 * params+0x164f +
	//  params+0x74f * arg, 0, params+0x50f) journaled 6
	//  into params+0x54f. Clamp follows the native
	//  comiss preset pattern (NaN passes through);
	//  tail decrease (@0x48CD50).
	static void State_810B60(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const vehicle = NavVehicleNode(node);
		if (vehicle && vehicle->m_Parameters)
		{
			uint32_t* const vp = vehicle->m_Parameters;
			auto vpF = [&](int off) -> float&
			{
				return *reinterpret_cast<float*>(&vp[off / sizeof(uint32_t)]);
			};
			const float arg = args ? *(const float*)args : 0.0f;
			vehicle->_86B4B0(0xA7);
			vp[0x3A4 / sizeof(uint32_t)] = 0;
			auto clamp = [](float v, float hi) -> float
			{
				if (v < 0.0f)
					return 0.0f;
				return v > hi ? hi : v;
			};
			if (!(arg > 0.0f))
			{
				vehicle->_86B4B0(0xA1);
				vp[0x38C / sizeof(uint32_t)] = 1;
				vehicle->_86B4B0(0x9F);
				vp[0x384 / sizeof(uint32_t)] = 0;
				const float v = clamp(arg * arg * vpF(0x164) - vpF(0x74) * arg,
				                      vpF(0x6C));
				vehicle->_86B4B0(0xD);
				vpF(0x70) = v;
			}
			else
			{
				vehicle->_86B4B0(0xA1);
				vp[0x38C / sizeof(uint32_t)] = 0;
				vehicle->_86B4B0(0x9F);
				vp[0x384 / sizeof(uint32_t)] = 1;
				const float v = clamp(arg * arg * vpF(0x164) + vpF(0x74) * arg,
				                      vpF(0x50));
				vehicle->_86B4B0(6);
				vpF(0x54) = v;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x16C (@0x814A40,
	//  objdump): stores method information pairing
	//  Handler_811AE0 -> null on this node with a null
	//  baked dummy (field_4 = -1, @0x48CDF0); tail
	//  decrease (@0x48CD50).
	static void State_814A40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_811AE0, -1, nullptr,
		                               node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x16C (@0x811AB0,
	//  objdump): stores method information pairing
	//  Handler_811380 -> null on this node with a null
	//  baked dummy (field_4 = -1, @0x48CDF0); tail
	//  decrease (@0x48CD50).
	static void State_811AB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_811380, -1, nullptr,
		                               node, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x16C (@0x810FD0,
	//  objdump): through the node+0x40 -> params+0x48
	//  vehicle node, zeroes params+0x3A4 (journal 0xA7),
	//  +0x38C (0xA1), +0x384 (0x9F), +0x3A8 (0xA8),
	//  +0x39C (0xA5), +0x394 (0xA3); journal 6 copies
	//  params+0x50f into params+0x54f; journal 0xD
	//  copies params+0x6Cf into params+0x70f; tail
	//  decrease (@0x48CD50).
	static void State_810FD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const vehicle = NavVehicleNode(node);
		if (vehicle && vehicle->m_Parameters)
		{
			uint32_t* const vp = vehicle->m_Parameters;
			auto zeroStep = [&](int journal, int off)
			{
				vehicle->_86B4B0((uint32_t)journal);
				vp[off / sizeof(uint32_t)] = 0;
			};
			zeroStep(0xA7, 0x3A4);
			zeroStep(0xA1, 0x38C);
			zeroStep(0x9F, 0x384);
			zeroStep(0xA8, 0x3A8);
			zeroStep(0xA5, 0x39C);
			zeroStep(0xA3, 0x394);
			vehicle->_86B4B0(6);
			vp[0x54 / sizeof(uint32_t)] = vp[0x50 / sizeof(uint32_t)];
			vehicle->_86B4B0(0xD);
			vp[0x70 / sizeof(uint32_t)] = vp[0x6C / sizeof(uint32_t)];
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x16E (@0x810F50,
	//  objdump): through the node+0x40 -> params+0x48
	//  vehicle node: journal 0xA8, params+0x3A8 = 1;
	//  tail decrease (@0x48CD50).
	static void State_810F50(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const vehicle = NavVehicleNode(node);
		if (vehicle && vehicle->m_Parameters)
		{
			vehicle->_86B4B0(0xA8);
			vehicle->m_Parameters[0x3A8 / sizeof(uint32_t)] = 1;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x16F (@0x810F90,
	//  objdump): through the node+0x40 -> params+0x48
	//  vehicle node: journal 0xA8, params+0x3A8 = 0;
	//  tail decrease (@0x48CD50).
	static void State_810F90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const vehicle = NavVehicleNode(node);
		if (vehicle && vehicle->m_Parameters)
		{
			vehicle->_86B4B0(0xA8);
			vehicle->m_Parameters[0x3A8 / sizeof(uint32_t)] = 0;
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x170 (@0x814BC0,
	//  objdump): copies the args vec words into this
	//  node's params with a journal before each store:
	//  journal 0, params+4/+8/+0xC = args words 0/1/2;
	//  journal 1, params+0x10 = args word 3; journal 3,
	//  params+0x18 = args word 5; journal 2,
	//  params+0x14 = args word 4; journal 4,
	//  params+0x1C = args word 6; journal 7,
	//  params+0x38 = args word 7. Stores method
	//  information pairing Handler_810AA0 ->
	//  Handler_811AE0 on this node with
	//  GlobalScriptsArray[215] (@0xA3BB00) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50) on the
	//  calling thread.
	static void State_814BC0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters)
		{
			uint32_t* const params = node->m_Parameters;
			const uint32_t* const argWords = (const uint32_t*)args;
			auto argWord = [&](int index) -> uint32_t
			{
				return argWords ? argWords[index] : 0;
			};
			node->_86B4B0(0);
			params[0x04 / sizeof(uint32_t)] = argWord(0);
			params[0x08 / sizeof(uint32_t)] = argWord(1);
			params[0x0C / sizeof(uint32_t)] = argWord(2);
			node->_86B4B0(1);
			params[0x10 / sizeof(uint32_t)] = argWord(3);
			node->_86B4B0(3);
			params[0x18 / sizeof(uint32_t)] = argWord(5);
			node->_86B4B0(2);
			params[0x14 / sizeof(uint32_t)] = argWord(4);
			node->_86B4B0(4);
			params[0x1C / sizeof(uint32_t)] = argWord(6);
			node->_86B4B0(7);
			params[0x38 / sizeof(uint32_t)] = argWord(7);
		}
		thread->StoreMethodInformation(&Handler_810AA0, 0, &Handler_811AE0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[215]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x171 (@0x814A70,
	//  objdump): triggers global script 0x15F
	//  (@0x86A340, null args) on this node; a saved
	//  callstack ref bails to the tail. Otherwise zeroes
	//  the node+0x40 -> params+0x48 vehicle node's
	//  rear (@0x4CF430, +0x298) and front (@0x4CF3C0,
	//  +0x288) point velocities (plain vec4 stores of
	//  the all-zero constant-pool vector with w zeroed;
	//  see SetVehiclePointVelocity), stores method
	//  information pairing Handler_811AE0 ->
	//  Handler_811100 on this node with
	//  GlobalScriptsArray[215] (@0xA3BB00) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_814A70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Trig86A340(node, 0x15F, nullptr);
		if (thread && !thread->HasCallStackRef())
		{
			Node* const vehicle = NavVehicleNode(node);
			const Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			SetVehiclePointVelocity(vehicle, 0x298, zeroVec);
			SetVehiclePointVelocity(vehicle, 0x288, zeroVec);
			thread->StoreMethodInformation(&Handler_811AE0, -1, &Handler_811100,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[215]);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x172 (@0x814B90,
	//  objdump): stores method information pairing
	//  Handler_811100 -> Handler_811AE0 on this node with
	//  GlobalScriptsArray[215] (@0xA3BB00) via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_814B90(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_811100, -1, &Handler_811AE0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[215]);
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

	//  Purpose: TriggerGlobalScript (@0x86A340) on a node; the
	//  Node-side invalid-target guard applies (see Node.cpp).
	static void Trig86A340(Node* node, int scriptId, void* args)
	{
		if (node)
			node->TriggerGlobalScript(scriptId, args);
	}

	//  Purpose: navigator vehicle node through the raw
	//  chain node+0x40 object -> its params+0x48 word
	//  (ParamNode plausibility guard port-side); nullptr
	//  when a link is missing.
	static Node* NavVehicleNode(Node* node)
	{
		if (!node)
			return nullptr;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		return node40 ? ParamNode(node40, 0x48) : nullptr;
	}

	//  Purpose: store a vehicle point-velocity vec4 at a
	//  raw byte offset on a vehicle node (front +0x288,
	//  rear +0x298; Trigger_Activate_Player precedent —
	//  the native setters @0x4CF3C0/@0x4CF430 are SecuROM
	//  VM thunks, modelled as plain vec4 stores).
	static void SetVehiclePointVelocity(Node* vehicle, int byteOffset,
	                                    const Vector4f& velocity)
	{
		if (!vehicle)
			return;
		float* dst = reinterpret_cast<float*>((char*)vehicle + byteOffset);
		dst[0] = velocity.x;
		dst[1] = velocity.y;
		dst[2] = velocity.z;
		dst[3] = velocity.a;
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
	//  (@0x87AE10) modelling for Handler_811380's slot2
	//  (Conveyor_root / camera_sound_ctrl precedent). The
	//  slot is not nulled by native Delete; the port zeroes
	//  it after freeing.
	static void GenericResReturnNew(int& slot)
	{
		slot = (int)(uintptr_t)new uint32_t[2]();
	}

	static void GenericResDelete(int& slot)
	{
		delete[] (uint32_t*)(uintptr_t)(uint32_t)slot;
		slot = 0;
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vehicle_navigator", "Node", false, true);

		//  *(inst+0x60) = 0x8112C0 (native ctor).
		inst->SetField60(&Handler_8112C0);

		inst->AddMember(0x651, nullptr, 0);
		inst->AddMember(0x652, nullptr, 0);
		inst->AddMember(0x653, nullptr, 0);
		inst->AddMember(0x654, nullptr, 0);
		inst->AddMember(0x655, nullptr, 0);
		inst->AddMember(0x656, nullptr, 0);
		inst->AddMember(0x657, nullptr, 0);
		inst->AddMember(0x658, nullptr, 0);
		inst->AddMember(0x659, nullptr, 0);

		inst->AddMethod(0x90, &Handler_810AA0, &State_810D90);
		inst->AddMethod(0x91, &Handler_810AA0, &State_810EF0);
		inst->AddMethod(0x11e, &Handler_810A50, &State_811290);
		inst->AddMethod(0x13a, &Handler_8112C0, &State_811340);
		inst->AddMethod(0x15b, &Handler_810AA0, &State_810B30);
		inst->AddMethod(0x15f, &Handler_810AA0, &State_810D10);
		inst->AddMethod(0x16a, &Handler_810AA0, &State_810B60);
		inst->AddMethod(0x16c, &Handler_811AE0, &State_814A40);
		inst->AddMethod(0x16c, &Handler_811380, &State_811AB0);
		inst->AddMethod(0x16c, &Handler_810AA0, &State_810FD0);
		inst->AddMethod(0x16e, &Handler_810AA0, &State_810F50);
		inst->AddMethod(0x16f, &Handler_810AA0, &State_810F90);
		inst->AddMethod(0x170, &Handler_810AA0, &State_814BC0);
		inst->AddMethod(0x171, &Handler_811AE0, &State_814A70);
		inst->AddMethod(0x172, &Handler_811100, &State_814B90);

		inst->AddLocal(&Handler_8112C0, tTRUTH);
		inst->AddLocal(&Handler_810A50, nullptr);
		inst->AddLocal(&Handler_810AA0, nullptr);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tVECTOR);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, nullptr);
		inst->AddLocal(&Handler_811AE0, tINTEGER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tVECTOR);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tVECTOR);
		inst->AddLocal(&Handler_811AE0, tQUATERNION);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tTRUTH);
		inst->AddLocal(&Handler_811AE0, tNUMBER);
		inst->AddLocal(&Handler_811100, nullptr);
		inst->AddLocal(&Handler_811380, tTRUTH);
		inst->AddLocal(&Handler_811380, tNUMBER);
		inst->AddLocal(&Handler_811380, nullptr);
		inst->AddLocal(&Handler_811380, tINTEGER);
		inst->AddLocal(&Handler_811380, tINTEGER);

		inst->CalculateSize();
		
		return inst;
	};
};

vehicle_navigator::Create();
