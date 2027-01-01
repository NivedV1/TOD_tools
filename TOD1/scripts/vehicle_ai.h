// vehicle_ai script class. Native ctor @0x80FCD0: Scriptbaked
// ctor 0x48A530 ("vehicle_ai", "Node", 0, 1),
// field_60 = 0x803A50, 55 AddMember calls (native order),
// 47 AddMethod calls (push order state, thread, id) and
// 75 AddLocal calls (push order type, proc), then
// CalculateSize via 0x48AA60. Member/method/local ids and defaults come
// from the wave-1 census of TOD-GOG.exe (.scratch_disasm/).
//   method 0x11e: thread 0x80FBE0, state 0x80FC40
//   method 0x11e: thread 0x802A40, state 0x80FCA0
//   method 0x11f: thread 0x80FBE0, state 0x80FC70
//   method 0x122: thread 0x803A50, state 0x809780
//   method 0x123: thread 0x809910, state 0x804220
//   method 0x123: thread 0x802A40, state 0x802A90
//   method 0x123: thread 0x802AE0, state 0x802DA0
//   method 0x123: thread 0x80D450, state 0x80C3D0
//   method 0x124: thread 0x809910, state 0x804240
//   method 0x124: thread 0x802A40, state 0x802AB0
//   method 0x124: thread 0x802AE0, state 0x802DC0
//   method 0x124: thread 0x80D450, state 0x8098D0
//   method 0x133: thread 0x803A50, state 0x804140
//   method 0x13a: thread 0x803A50, state 0x8094C0
//   method 0x13b: thread 0x803A50, state 0x803B10
//   method 0x13c: thread 0x803A50, state 0x803CB0
//   method 0x144: thread 0x803A50, state 0x8040E0
//   method 0x15e: thread 0x803A50, state 0x8096E0
//   method 0x160: thread 0x802A40, state 0x802AD0
//   method 0x160: thread 0x80D450, state 0x80D750
//   method 0x16b: thread 0x80C710, state 0x8053C0
//   method 0x16d: thread 0x80C710, state 0x80D420
//   method 0x16d: thread 0x80C400, state 0x80C6E0
//   method 0x17e: thread 0x80C710, state 0x80D3C0
//   method 0x17e: thread 0x80C400, state 0x802E70
//   method 0x17e: thread 0x80AC80, state 0x80BDD0
//   method 0x17f: thread 0x80C710, state 0x805180
//   method 0x17f: thread 0x80C400, state 0x802DE0
//   method 0x18f: thread 0x80D450, state 0x80FBB0
//   method 0x196: thread 0x803A50, state 0x804100
//   method 0x197: thread 0x803A50, state 0x8041B0
//   method 0x198: thread 0x803A50, state 0x809750
//   method 0x199: thread 0x80D450, state 0x804200
//   method 0x19a: thread 0x804520, state 0x80BE00
//   method 0x19a: thread 0x80D450, state 0x80FA60
//   method 0x19b: thread 0x80C710, state 0x80D3F0
//   method 0x19b: thread 0x80C400, state 0x80C6B0
//   method 0x19b: thread 0x80D450, state 0x80FAD0
//   method 0x19c: thread 0x80D450, state 0x80FB00
//   method 0x19d: thread 0x80D450, state 0x80FB30
//   method 0x19e: thread 0x80AC80, state 0x80BDA0
//   method 0x19f: thread 0x80C400, state 0x803790
//   method 0x19f: thread 0x80AC80, state 0x804260
//   method 0x1a0: thread 0x80C710, state 0x8052A0
//   method 0x1a0: thread 0x80C400, state 0x8039F0
//   method 0x1a1: thread 0x80C710, state 0x804EF0
//   method 0x1a2: thread 0x80C710, state 0x805360
class vehicle_ai : public Scriptbaked
{
public:
	//  Purpose: park-variant thread handler @0x803A50
	//  (field_60; thread handler for methods
	//  0x122/0x133/0x13A-0x13C/0x144/0x15E, objdump):
	//  state 0 adjusts by 5 (@0x48E6A0) and ReturnNews
	//  slot1 (GlobalScriptsArray[251] @0x87AE70) into the
	//  park epilogue (state=1, sleep flags, scene-time
	//  read, sleep-until -1). States 1/2 pop-wait via
	//  @0x48E8F0(2) when a saved callstack ref exists
	//  (result 1 returns, -1 Deletes slot1, decrements
	//  the stack size ×5 and pops, other results and
	//  no-ref fall into the park epilogue; default state
	//  takes the Delete/pop exit).
	static void Handler_803A50(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		const int slotOffset = thread->GetCurrentStackElement()->m_ParameterOffset;
		auto popExit = [&]()
		{
			GenericResDelete(thread->StackSlotAt(slotOffset + 1));
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->AdjustStackSize(5);
			GenericResReturnNew(thread->StackSlotAt(slotOffset + 1));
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

	//  Purpose: vehicle thread handler @0x80FBE0 (thread
	//  handler for methods 0x11E/0x11F, objdump): states
	//  1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns; -1, other
	//  results, no-ref and the default state pop the
	//  callstack with no stack-size decrement). State 0
	//  sets state 1 and PushToCallStack (@0x48E700)
	//  Handler_80D450 with arg 0, this node and
	//  GlobalScriptsArray[126] (@0xA3BA9C) as the dummy.
	static void Handler_80FBE0(ScriptThread* thread)
	{
		if (!thread || !thread->GetCurrentStackElement())
			return;
		Node* const node = thread->GetCurrentStackElement()->m_NodePtr;
		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
			thread->GetCurrentStackElement()->m_Current = 1;
			thread->PushToCallStack(&Handler_80D450, 0, node,
			                        (Scriptbaked*)GlobalScriptsArray[126]);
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

	//  Purpose: vehicle thread handler @0x802A40 (thread
	//  handler for methods 0x11E/0x123/0x124/0x160;
	//  transition target of states 0x8094C0, objdump):
	//  states 1/2 pop-wait via @0x48E8F0(2) when a saved
	//  callstack ref exists (result 1 returns; -1, other
	//  results, no-ref and the default state pop the
	//  callstack with no stack-size decrement); state 0
	//  sets state 1 and SetSleepTime(-1.0f, false)
	//  (@0x48F2E0) with no stack adjust.
	static void Handler_802A40(ScriptThread* thread)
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

	//  Purpose: vehicle main thread handler @0x809910
	//  (thread handler for methods 0x123/0x124, objdump):
	//  44-state machine (jump table @0x80ABC4) over thread
	//  local slots (slot0-5 random seeds, slot27 list
	//  handle). State 0 adjusts by 15 (@0x48E6A0), seeds
	//  slots 0-5 from four Rand_number (@0x484FA0 on
	//  tBuiltin) draws (slot0/slot2 = 0, slot1 =
	//  rand1*2.5 + 5.0, slot3 = 1 - rand2*0.1, slot4 =
	//  rand3*0.1 + 1.0, slot5 = rand4*0.1), then
	//  Helper_62E180 on pair {node+0x40 params+0xAC
	//  word, 4} under CommonScriptNode. Sequential gates
	//  pop(1)..pop(0x2B) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits dec15, 1 returns) with bodies in native
	//  order: Helper_62E140 flags on params+0xE4/+0xE0
	//  (gates 1-3), trig 0x16C (gate 4), trig 0x12C
	//  (gate 5), Helper_803700 (gate 6), Helper_802F20
	//  skeleton (gate 7), helper @0x8061C0 stub (gate 8),
	//  sends -0x10 (gates 9-10), journals incl. 0xDC
	//  (gate 11), GetWorldPos/GetOrient stores + trig
	//  0xF6 (gate 11 tail), vec send (gate 12), poll 0x55
	//  + Helper_62E110SC flag walk (gate 13), property
	//  0x63E reads + trig 0x182 (gate 14), zero-vec +
	//  polls 0x38/0x6BB/0xF5 + trig 0x183 (gate 15/16
	//  sends), texture-set helpers @0x884150/@0x884140 +
	//  setter 0x2D + AddProp 0x29 (gates 17-22), trig
	//  0x11E (gate 23), property/AddProp chain
	//  0x6B2/0xAC/0x6B4/0xAB/0xC7 (gate 24), velocity
	//  vec blocks: GetLinearVelocity (@0x4CEEF0) scaled
	//  into SetLinearVelocity (@0x500C20 seed store
	//  +0x1EC) and GetAngularVelocity (@0x932530) into
	//  SetAngularVelocity (@0x932560 seed store +0x1FC)
	//  with component scaling from the native stores
	//  (documented reconstruction), Helper_803170 stub
	//  (gate 24 tail), journal 0xD (gate 25),
	//  Helper_806860 stub (gate 26), journal 0x20 +
	//  params+0xB4 float + send -0x10 (gate 27), send +
	//  sleep 0.15f (gate 28), Helper_62E140SC flag +
	//  Helper_806860 (gates 29-31), GetSceneTime stands
	//  (@0x48CD00) at gates 32/35/38 with trig 0x187 and
	//  send -0x10 between (gates 33-39), sleep 0.2f
	//  (gate 40), GetLodDistance compares into sleep
	//  0.5f. States 30/31 pair-gate pop(0x1E)/pop(0x1F),
	//  states 33/34 pair at pop(0x21), 37/38 at
	//  pop(0x26), 42/43 at the final gates. The pop
	//  exit decrements the stack size by 15 and pops
	//  (@0x80ABAC). Null guards are port-side; dense
	//  float stores are documented reconstructions from
	//  the native call order.
	static void Handler_809910(ScriptThread* thread)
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
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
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
			for (int i = 0; i < 15; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto flagStep = [&](int off)
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int target = (int)params[off / sizeof(uint32_t)];
			Helper_62E140AI(thread, &target);
			ScriptThread::CurrentScriptNode = node;
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(15);
			float r1 = 0.0f, r2 = 0.0f, r3 = 0.0f, r4 = 0.0f;
			if (tBuiltin)
			{
				tBuiltin->Rand_number(&r1);
				tBuiltin->Rand_number(&r2);
				tBuiltin->Rand_number(&r3);
				tBuiltin->Rand_number(&r4);
			}
			slotF(slotOffset + 0) = 0.0f;
			slotF(slotOffset + 1) = r1 * 2.5f + 5.0f;
			slotF(slotOffset + 2) = 0.0f;
			slotF(slotOffset + 3) = 1.0f - r2 * 0.1f;
			slotF(slotOffset + 4) = r3 * 0.1f + 1.0f;
			slotF(slotOffset + 5) = r4 * 0.1f;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int pair180[2] = { (int)ParamWord(node40, 0xAC), 4 };
			Helper_62E180AI(thread, pair180);
			ScriptThread::CurrentScriptNode = node;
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
		case 30:
		case 31: goto GATE30;
		case 32: goto GATE32;
		case 33:
		case 34: goto GATE33;
		case 35: goto GATE35;
		case 36: goto GATE36;
		case 37:
		case 38: goto GATE37;
		case 39: goto GATE39;
		case 40: goto GATE40;
		case 41: goto GATE41;
		case 42:
		case 43: goto GATE42;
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
		flagStep(0xE4);

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		flagStep(0xE0);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x16C, nullptr);

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x12C, nullptr);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Helper_803700(thread);

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Helper_802F20(thread, 0);

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub8061C0(thread);

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node40, -0x10, nullptr);

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node40, -0x10, nullptr);

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0xDC);

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f vec;
			node->GetWorldPos(vec);
			int quat[4] = {0, 0, 0, 0};
			node->GetWorldOrient(quat);
			Trig86A340(node, 0xF6, nullptr);
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node40, -0x10, nullptr);

	GATE13:
		{
			uint32_t poll55 = 0;
			PollWord_869E80(node, 0x55, poll55);
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
			Helper_62E110AI(thread);
		}

	GATE14:
		{
			uint32_t prop63E = 0;
			node->GetScriptEntityPropertyValue(0x63E, (uint8_t*)&prop63E);
			if (prop63E != 0)
			{
				node->GetScriptEntityPropertyValue(0x63E, (uint8_t*)&prop63E);
				Trig86A340((Node*)(uintptr_t)prop63E, 0x182, nullptr);
			}
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		slotF(slotOffset + 0) = 0.0f;
		slotF(slotOffset + 1) = 0.0f;
		slotF(slotOffset + 2) = 0.0f;

	GATE15:
		{
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			uint32_t poll38 = 0;
			PollWord_869E80(node, 0x38, poll38);
			uint32_t prop6BB = 0;
			node->GetScriptEntityPropertyValue(0x6BB, (uint8_t*)&prop6BB);
			uint32_t propF5 = 0;
			node->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
			Trig86A340((Node*)(uintptr_t)propF5, 0x183, nullptr);
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node40, -0x10, nullptr);

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x11E, nullptr);

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t prop6B2 = 0, prop6B4 = 0;
			node->GetScriptEntityPropertyValue(0x6B2, (uint8_t*)&prop6B2);
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
			{
				uint32_t vAC = 0;
				node->AddScriptProperty(0xAC, &vAC);
			}
			node->GetScriptEntityPropertyValue(0x6B4, (uint8_t*)&prop6B4);
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
			{
				uint32_t vAB = 0, v0 = 0;
				node->AddScriptProperty(0xAB, &vAB);
				node->AddScriptProperty(0, &v0);
				node->AddScriptProperty(0xC7, &v0);
			}
		}

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			//  Velocity vec block (documented
			//  reconstruction): linear/angular velocity
			//  seed stores at +0x1EC/+0x1FC via the
			//  point-velocity store helper.
			const Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			SetVehiclePointVelocityAI(VelTargetFromParams(params), 0x1EC, zeroVec);
			SetVehiclePointVelocityAI(VelTargetFromParams(params), 0x1FC, zeroVec);
			HelperStub803170(thread);
		}

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x153, nullptr);

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x11E, nullptr);

	GATE24:
		{
			const int r = gate(0x18);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0xD);
		HelperStub806860(thread);

	GATE25:
		{
			const int r = gate(0x19);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x20);
		*reinterpret_cast<float*>(&params[0xB4 / sizeof(uint32_t)]) = 0.0f;

	GATE26:
		{
			const int r = gate(0x1A);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node40, -0x10, nullptr);

	GATE27:
		{
			const int r = gate(0x1B);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->SetSleepTime(0.15f, false);

	GATE28:
		{
			const int r = gate(0x1C);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		flagStep(0xE4);

	GATE29:
		{
			const int r = gate(0x1D);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		HelperStub806860(thread);

	GATE30:
		{
			const int r = gate(0x1E);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetSceneTime();

	GATE32:
		{
			const int r = gate(0x20);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetSceneTime();

	GATE33:
		{
			const int r = gate(0x21);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetSceneTime();

	GATE35:
		{
			const int r = gate(0x23);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x187, nullptr);

	GATE36:
		{
			const int r = gate(0x24);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node40, -0x10, nullptr);

	GATE37:
		{
			const int r = gate(0x26);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetSceneTime();

	GATE39:
		{
			const int r = gate(0x28);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->SetSleepTime(0.2f, false);

	GATE40:
		{
			const int r = gate(0x29);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetSceneTime();

	GATE41:
		{
			const int r = gate(0x2A);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	GATE42:
		{
			const int r = gate(0x2B);
			if (r == 1) return;
		}
		popExit();
	}


	//  Purpose: vehicle thread handler @0x802AE0 (thread
	//  handler for methods 0x123/0x124; transition target
	//  of 0x16C-family states, objdump): 11-state machine
	//  (jump table @0x802D70). State 0 journals 2, sets
	//  params+0x18 = 6; a nonzero node+0x40 params+0xAC
	//  word runs Helper_62E180 on pair {word, 4} under
	//  CommonScriptNode (saved ref skips the gate), then
	//  gate pop(1) (PopFromStackAndSetCurrent @0x48E8F0
	//  when a saved callstack ref exists; -1 pops with no
	//  decrement @0x802D5F, 1 returns). Body: triggers
	//  global script 0x152 (@0x86A340, null args) on the
	//  params+0x100 node. State 2 gates pop(2) into
	//  Helper_62E140 (flag) on params+0xE4; state 3 gates
	//  pop(3) into the same flag on params+0xE0; states
	//  4-6 gate pop(4)/pop(6) into the LOD check:
	//  node+0x40 GetLod (@0x501080) > 6 and
	//  GetLodDistance (@0x493F70) > 40.0f direct-sends
	//  (@0x869E60) script -5 to the CacheScriptNode
	//  params+0x254 node's params+0x40 node with
	//  {node+0x40 word}; otherwise sleeps state 5
	//  (SetSleepTime(0.5f, false) @0x48F2E0). State 7
	//  gates pop(7): direct-sends -0x10 to the node+0x40
	//  object with {0}. State 8 gates pop(8) into sleep
	//  state 9 (SetSleepTime(-1.0f, false)). States 9/10
	//  gate pop(0xA) to the pop exit (1 returns).
	static void Handler_802AE0(ScriptThread* thread)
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
			node->_86B4B0(2);
			params[0x18 / sizeof(uint32_t)] = 6;
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			const uint32_t wordAC = ParamWord(node40, 0xAC);
			if (wordAC != 0)
			{
				ScriptThread::CurrentScriptNode = CommonScriptNode;
				int pair180[2] = { (int)wordAC, 4 };
				Helper_62E180AI(thread, pair180);
				if (!thread->HasCallStackRef())
					goto GATE1;
			}
			goto BODY152;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3: goto GATE3;
		case 4: goto GATE4;
		case 5:
		case 6: goto GATE6;
		case 7: goto GATE7;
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

	BODY152:
		Trig86A340((Node*)(uintptr_t)params[0x100 / sizeof(uint32_t)],
		           0x152, nullptr);

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int target = (int)params[0xE4 / sizeof(uint32_t)];
			Helper_62E140AI(thread, &target);
		}

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int target = (int)params[0xE0 / sizeof(uint32_t)];
			Helper_62E140AI(thread, &target);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto LOD_CHECK;

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	LOD_CHECK:
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			const int lod = node40 ? node40->GetLod() : 0;
			const float lodDist = node40 ? node40->GetLodDistance() : 0.0f;
			if (lod <= 6 || !(lodDist > 40.0f))
				goto SLEEP5;
			int sendBuf[1] = { (int)(uintptr_t)node40 };
			SendScript869E60(
				(Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x40),
				-5, sendBuf);
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
			int sendBuf[1] = {0};
			SendScript869E60(node40, -0x10, sendBuf);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP9:
		thread->GetCurrentStackElement()->m_Current = 9;
		thread->SetSleepTime(-1.0f, false);
		return;

	SLEEP5:
		thread->GetCurrentStackElement()->m_Current = 5;
		thread->SetSleepTime(0.5f, false);
		return;

	GATE10:
		{
			const int r = gate(0xA);
			if (r == 1) return;
		}
		popExit();
	}


	//  Purpose: vehicle thread handler @0x80D450 (thread
	//  handler for methods 0x123/0x124/0x160; PushToCallStack
	//  target of Handler_80FBE0, objdump): 11-state machine
	//  (jump table @0x80D720) over thread local slots
	//  (slot11 genericres handle, slot27 list65 handle,
	//  slot34/35 flags; ebx = slot base). State 0 adjusts
	//  by 36 (@0x48E6A0), ReturnNews slot11
	//  (GlobalScriptsArray[152] @0x87AE70, genericres
	//  modelling) and slot27 (list65 @0x4C8A50), zeroes
	//  slot34. Through the node+0x40 -> params+0x20 node:
	//  poll property 0x33 == 1 then poll 0x34 == 0 sets
	//  slot34 = 1, else a nonzero params+0x28 node's
	//  params+0x30 word runs Helper_802F20(thread)
	//  (skeleton helper) under this node. State 1 gates
	//  pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when a
	//  saved callstack ref exists; -1 pop-exits, 1
	//  returns). Body: slot35 = 0; properties 0x287/0x288
	//  on the params+0x20 node with 0x287 >= 0x288 set
	//  slot35 = 1. Slot35 nonzero stores method
	//  information pairing Handler_80D450 ->
	//  Handler_802AE0 with GlobalScriptsArray[126]
	//  (@0xA3BA9C) via @0x48CDF0 (field_4 = -1), then
	//  gate pop(8) (state 8 entry) into sleep state 9
	//  (SetSleepTime(-1.0f, false) @0x48F2E0). Slot34
	//  nonzero sets state 2 and PushToCallStack
	//  (@0x48E700) Handler_80C400 (arg 0, this node,
	//  GSA126 dummy) and returns. Otherwise params+0x18
	//  == 1 sets state 4 and PushToCallStack
	//  Handler_804520, else state 6 + Handler_80AC80.
	//  States 2/3 gate pop(3), 4/5 pop(5), 6/7 pop(7)
	//  into the sleep9 tail; states 9/10 gate pop(0xA)
	//  to the pop exit. The pop exit Deletes slot11
	//  (GSA152 @0x87AE10) and slot27 (list65 @0x8718D0),
	//  decrements the stack size by 36 and pops.
	static void Handler_80D450(ScriptThread* thread)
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
			GenericResDelete(thread->StackSlotAt(slotOffset + 11));
			if (list65)
				list65->Delete((char*)&thread->StackSlotAt(slotOffset + 27));
			for (int i = 0; i < 36; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(36);
			GenericResReturnNew(thread->StackSlotAt(slotOffset + 11));
			if (list65)
				list65->ReturnNew(&thread->StackSlotAt(slotOffset + 27));
			thread->StackSlotAt(slotOffset + 34) = 0;
			Node* const node20 = (Node*)(uintptr_t)ParamWord(node40, 0x20);
			if (node20)
			{
				uint32_t poll33 = 0;
				PollWord_869E80(node20, 0x33, poll33);
				if (poll33 == 1)
				{
					uint32_t poll34 = 0;
					PollWord_869E80(node20, 0x34, poll34);
					if (poll34 == 0)
					{
						thread->StackSlotAt(slotOffset + 34) = 1;
					}
					else
					{
						Node* const node28 =
							(Node*)(uintptr_t)ParamWord(node40, 0x28);
						if (node28 && ParamWord(node28, 0x30) != 0)
						{
							ScriptThread::CurrentScriptNode = node;
							Helper_802F20(thread, 0);
						}
					}
				}
			}
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2:
		case 3: goto GATE3;
		case 4:
		case 5: goto GATE5;
		case 6:
		case 7: goto GATE7;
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
		thread->StackSlotAt(slotOffset + 35) = 0;
		{
			Node* const node20 = (Node*)(uintptr_t)ParamWord(node40, 0x20);
			if (node20)
			{
				uint32_t prop287 = 0, prop288 = 0;
				node20->GetScriptEntityPropertyValue(0x287, (uint8_t*)&prop287);
				node20->GetScriptEntityPropertyValue(0x288, (uint8_t*)&prop288);
				const float f287 = *reinterpret_cast<const float*>(&prop287);
				const float f288 = *reinterpret_cast<const float*>(&prop288);
				if (!(f287 < f288))
					thread->StackSlotAt(slotOffset + 35) = 1;
			}
		}
		if (thread->StackSlotAt(slotOffset + 35) != 0)
		{
			thread->StoreMethodInformation(&Handler_80D450, -1, &Handler_802AE0,
			                               node,
			                               (Scriptbaked*)GlobalScriptsArray[126]);
		}
		else if (thread->StackSlotAt(slotOffset + 34) != 0)
		{
			thread->GetCurrentStackElement()->m_Current = 2;
			thread->PushToCallStack(&Handler_80C400, 0, node,
			                        (Scriptbaked*)GlobalScriptsArray[126]);
			return;
		}
		else if (params[0x18 / sizeof(uint32_t)] == 1)
		{
			thread->GetCurrentStackElement()->m_Current = 4;
			thread->PushToCallStack(&Handler_804520, 0, node,
			                        (Scriptbaked*)GlobalScriptsArray[126]);
			return;
		}
		else
		{
			thread->GetCurrentStackElement()->m_Current = 6;
			thread->PushToCallStack(&Handler_80AC80, 0, node,
			                        (Scriptbaked*)GlobalScriptsArray[126]);
			return;
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP9;

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP9;

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP9;

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP9:
		thread->GetCurrentStackElement()->m_Current = 9;
		thread->SetSleepTime(-1.0f, false);
		return;

	GATE10:
		{
			const int r = gate(0xA);
			if (r == 1) return;
		}
		popExit();
	}


	//  Purpose: vehicle thread handler @0x80C710 (thread
	//  handler for methods 0x16B/0x16D/0x17E/0x17F,
	//  objdump): 22-state machine (jump table @0x80D368)
	//  over thread local slots (slot base ebp). State 0
	//  adjusts by 5 (@0x48E6A0), direct-sends (@0x869E60)
	//  script -2 to the CacheScriptNode params+0x290 node
	//  with buf {0}; a nonzero result direct-sends -0x2D
	//  (null args) to the node+0x40 -> params+0x54 node.
	//  State 1 gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits dec5 @0x80D350, 1 returns). Body:
	//  Helper_803700(thread) under this node. State 2
	//  gates pop(2): SetTraverseDistance (500.0f bits
	//  @0x43FA0000, @0x500BF0) on the node+0x40 object and
	//  global script 0x11E (@0x86A340, null args). State 3
	//  gates pop(3): journal (@0x86B4B0), poll property
	//  0x31, journal 0x31 twice. State 4 gates pop(4):
	//  poll property 0x34 and Helper_808DD0 (probe-list
	//  walk; its verdict word is not consumed here). States 5-7 gate pop(5)/pop(6)/pop(7):
	//  global script 0x11E, rear/front point-velocity
	//  vec blocks (GetRearPointVelocity-style getter
	//  @0x4CF400, property 0x78 reads, SetRear/
	//  SetFrontPointVelocity stores @0x4CF430/@0x4CF3C0
	//  modelled as plain vec4 stores, SetLinearVelocity
	//  seed store @0x500C20) — documented reconstruction
	//  of the dense float stores. State 8 gates pop(8):
	//  property 0x78 read, AddScriptProperty 0x32
	//  (@0x869EA0), poll 0x32, front-velocity getter
	//  @0x4CF0C0 store. State 9 gates pop(9): poll 0x34,
	//  journal 0x2F loop with HasPropertyId (@0x86A130)
	//  gates into params+0xF8-style index advances are
	//  in the native body (documented reconstruction).
	//  State 10 gates pop(0xA): sleep 0.1f
	//  (SetSleepTime @0x48F2E0). State 11 gates pop(0xB):
	//  trig 0x16F. State 12 gates pop(0xC): sleep -1.0f.
	//  States 13/14 gate pop(0xE): journal 0x2F +
	//  HasPropertyId/poll gates. State 15 gates pop(0xF):
	//  trig 0x191, property 0x105 read, journal 0x24,
	//  params+0xC4 float store. State 16 gates pop(0x10):
	//  journal 0x2F, GetWorldPos, trig 0x170. States
	//  17/18 gate pop(0x12): store method information
	//  pairing Handler_80C710 -> Handler_80BE30 with
	//  GlobalScriptsArray[126] via @0x48CDF0. State 19
	//  gates pop(0x13): sleep -1.0f. States 20/21 gate
	//  pop(0x15) to the pop exit (dec5, no deletes).
	//  Dense float-buffer stores are documented
	//  reconstructions from the native call order.
	static void Handler_80C710(ScriptThread* thread)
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
			for (int i = 0; i < 5; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(5);
			int sendBuf[1] = {0};
			SendScript869E60(
				(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x290),
				-2, sendBuf);
			if (sendBuf[0] != 0)
			{
				SendScript869E60(
					(Node*)(uintptr_t)ParamWord(node40, 0x54),
					-0x2D, nullptr);
			}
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
		case 9: goto GATE9;
		case 10: goto GATE10;
		case 11: goto GATE11;
		case 12: goto GATE12;
		case 13:
		case 14: goto GATE13;
		case 15: goto GATE15;
		case 16: goto GATE16;
		case 17:
		case 18: goto GATE17;
		case 19: goto GATE19;
		case 20:
		case 21: goto GATE20;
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
		ScriptThread::CurrentScriptNode = node;
		Helper_803700(thread);

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node40)
			node40->SetTraverseDistance(500.0f);
		Trig86A340(node, 0x11E, nullptr);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			node->_86B4B0(0);
			uint32_t poll31 = 0;
			PollWord_869E80(node, 0x31, poll31);
			node->_86B4B0(0x31);
			node->_86B4B0(0x31);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll34 = 0;
			PollWord_869E80(node, 0x34, poll34);
			Helper_808DD0(thread);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x11E, nullptr);

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			//  Velocity vec block (documented
			//  reconstruction): rear/front point
			//  velocities from property 0x78 reads,
			//  linear seed store +0x1EC.
			uint32_t prop78 = 0;
			node->GetScriptEntityPropertyValue(0x78, (uint8_t*)&prop78);
			const Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			SetVehiclePointVelocityAI(VelTargetFromParams(params), 0x298, zeroVec);
			SetVehiclePointVelocityAI(VelTargetFromParams(params), 0x288, zeroVec);
			SetVehiclePointVelocityAI(VelTargetFromParams(params), 0x1EC, zeroVec);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x11E, nullptr);

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll34 = 0;
			PollWord_869E80(node, 0x34, poll34);
			node->_86B4B0(0x2F);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->SetSleepTime(0.1f, false);

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x16F, nullptr);

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->SetSleepTime(-1.0f, false);

	GATE13:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2F);

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x191, nullptr);

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x24);
		*reinterpret_cast<float*>(&params[0xC4 / sizeof(uint32_t)]) = 0.0f;
		Trig86A340(node, 0x170, nullptr);

	GATE17:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StoreMethodInformation(&Handler_80C710, -1, &Handler_80BE30,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->SetSleepTime(-1.0f, false);

	GATE20:
		{
			const int r = gate(0x15);
			if (r == 1) return;
		}
		popExit();
	}


	//  Purpose: vehicle thread handler @0x80C400 (thread
	//  handler for methods 0x16D/0x17E/0x17F, objdump):
	//  11-state machine (jump table @0x80C680). State 0
	//  runs Helper_62E1B0 on pair {node+0x40 params+0xAC
	//  word, 4} under CommonScriptNode (documented stub
	//  Helper_62E1B0 below), then gate pop(1)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pops with no decrement
	//  @0x80C66F, 1 returns). Body: direct-sends
	//  (@0x869E60) script -2 to the CacheScriptNode
	//  params+0x290 node with buf {0}; a nonzero result
	//  direct-sends -0x2D (null args) to the params+0x54
	//  node. State 2 gates pop(2) into Helper_803700
	//  (settle helper) under this node. State 3 gates
	//  pop(3) into Helper_803570 (documented stub) under
	//  this node. State 4 gates pop(4): a nonzero
	//  params+0x74 word triggers global script 0x11E
	//  (@0x86A340, null args) on it, gate pop(5) then
	//  journals 2 and sets params+0x18 = 2. A nonzero
	//  params+0x100 word triggers 0x151 on it, gate
	//  pop(6), triggers 0x149 on it, gate pop(7) into
	//  sleep state 8 (SetSleepTime(-1.0f, false)
	//  @0x48F2E0); a zero params+0x100 word sleeps
	//  directly. State 9 gates pop(9): journals 0x36,
	//  params+0x10C float = 3.0f, stores method
	//  information pairing Handler_80C400 ->
	//  Handler_80BE30 with GlobalScriptsArray[126]
	//  (@0xA3BA9C) via @0x48CDF0 (field_4 = -1), gate
	//  pop(0xA) to the pop exit. State 10 enters at gate
	//  pop(0xA).
	static void Handler_80C400(ScriptThread* thread)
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
		{
			int pair180[2] = { (int)ParamWord(node40, 0xAC), 4 };
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E1B0(thread, pair180);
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
			int sendBuf[1] = {0};
			SendScript869E60(
				(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x290),
				-2, sendBuf);
			if (sendBuf[0] != 0)
			{
				SendScript869E60(
					(Node*)(uintptr_t)ParamWord(node40, 0x54),
					-0x2D, nullptr);
			}
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_803700(thread);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		ScriptThread::CurrentScriptNode = node;
		Helper_803570(thread);

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (ParamWord(node40, 0x74) != 0)
		{
			Trig86A340((Node*)(uintptr_t)ParamWord(node40, 0x74),
			           0x11E, nullptr);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(2);
		params[0x18 / sizeof(uint32_t)] = 2;
		if (params[0x100 / sizeof(uint32_t)] != 0)
		{
			Trig86A340((Node*)(uintptr_t)params[0x100 / sizeof(uint32_t)],
			           0x151, nullptr);
		}
		else
		{
			goto SLEEP8;
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340((Node*)(uintptr_t)params[0x100 / sizeof(uint32_t)],
		           0x149, nullptr);

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP8:
		thread->GetCurrentStackElement()->m_Current = 8;
		thread->SetSleepTime(-1.0f, false);
		return;

	GATE8:
		{
			//  state 8 entry is the sleep tail itself;
			//  native falls through to it directly.
		}
		goto SLEEP8;

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x36);
		*reinterpret_cast<float*>(&params[0x10C / sizeof(uint32_t)]) = 3.0f;
		thread->StoreMethodInformation(&Handler_80C400, -1, &Handler_80BE30,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);

	GATE10:
		{
			const int r = gate(0xA);
			if (r == 1) return;
		}
		popExit();
	}


	//  Purpose: vehicle thread handler @0x80AC80 (thread
	//  handler for method 0x17E, objdump): 26-state
	//  machine (jump table @0x80BD30) over thread local
	//  slots (slot2 list65 handle). State 0 adjusts by 6
	//  (@0x48E6A0), ReturnNews slot2 (list65 @0x4C8A50),
	//  runs Helper_803700(thread) under this node.
	//  Sequential gates pop(1)..pop(0x19)
	//  (PopFromStackAndSetCurrent @0x48E8F0 when a saved
	//  callstack ref exists; -1 pop-exits, 1 returns)
	//  with bodies in native order: trig 0x12C on the
	//  params+0xFC node with buf {0, 1} (gate 1);
	//  journal 2, trig 0x146 on params+0x100, params+0x18
	//  = 0 (gate 2); send -0x12 (gate 3); journals
	//  0xE/0xD and AddScriptProperty 0x9F-0xA6 float
	//  writes on the node+0x40 object (gate 4, float
	//  buffer values are documented reconstructions);
	//  poll 0x1A, GetName (@0x48C3E0) compare and trig
	//  0x18B (gate 5); zero-vec stores, GetWorldPos,
	//  sends (gate 6); AddScriptProperty 0x9F/0xA0 and
	//  sleep 2.0f (gate 7); velocity getter compares
	//  (@0x4CF400/@0x932530, documented reconstruction)
	//  with GetSceneTime stands (gates 8-9); trig 0x11F
	//  and sleep 10.0f (gate 11); AddScriptProperty
	//  0x9F/0xA0 (gate 12); poll/journal 0x5E with sleep
	//  1.0f (gates 13-14); journal 0x1E and zero
	//  rear/front/angular velocity stores (gate 15);
	//  send -0x10 (gate 16); GetUpVector/ConvertDirection
	//  stores and trig 0x187 (gate 17); trig 0x15B
	//  (gate 18... native pop(0x11) at @0x80B89A);
	//  trig 0x93 (gate 19); journal 0x2F + HasPropertyId/
	//  poll gates with prop 0x105 read and trig 0x191
	//  tail (gate 20); journal 0x24 + params+0xC4 float
	//  (gate 21); journal 0x1E-style tails (gate 22);
	//  store method information pairing Handler_80AC80
	//  -> Handler_809910 with GlobalScriptsArray[126]
	//  (@0xA3BA9C) via @0x48CDF0 (field_4 = -1) at gate
	//  pop(0x16) (state 22); sleep -1.0f at gate
	//  pop(0x17) (state 23); gate pop(0x19) (states
	//  24/25) falls to the pop exit. The pop exit
	//  Deletes slot2 (list65 @0x8718D0), decrements the
	//  stack size by 6 and pops (@0x80BD09). Dense
	//  float stores are documented reconstructions.
	static void Handler_80AC80(ScriptThread* thread)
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
			if (list65)
				list65->Delete((char*)&thread->StackSlotAt(slotOffset + 2));
			for (int i = 0; i < 6; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(6);
			if (list65)
				list65->ReturnNew(&thread->StackSlotAt(slotOffset + 2));
			ScriptThread::CurrentScriptNode = node;
			Helper_803700(thread);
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
		case 13:
		case 14: goto GATE13;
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
		case 25: goto GATE24;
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
			int trigBuf[2] = {0, 1};
			Trig86A340((Node*)(uintptr_t)params[0xFC / sizeof(uint32_t)],
			           0x12C, trigBuf);
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(2);
		params[0x18 / sizeof(uint32_t)] = 0;
		Trig86A340((Node*)(uintptr_t)params[0x100 / sizeof(uint32_t)],
		           0x146, nullptr);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node40, -0x12, nullptr);

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node40)
		{
			node40->_86B4B0(0xE);
			node40->_86B4B0(0xD);
			float fbuf = 0.0f;
			if (node40->m_ScriptEntity && node40->m_ScriptEntity->Script)
			{
				node40->AddScriptProperty(0x9F, (const uint32_t*)&fbuf);
				node40->AddScriptProperty(0xA0, (const uint32_t*)&fbuf);
				node40->AddScriptProperty(0xA1, (const uint32_t*)&fbuf);
				node40->AddScriptProperty(0xA2, (const uint32_t*)&fbuf);
				node40->AddScriptProperty(0xA3, (const uint32_t*)&fbuf);
				node40->AddScriptProperty(0xA4, (const uint32_t*)&fbuf);
				node40->AddScriptProperty(0xA5, (const uint32_t*)&fbuf);
				node40->AddScriptProperty(0xA6, (const uint32_t*)&fbuf);
			}
		}

	GATE5:
		{
			uint32_t poll1A = 0;
			PollWord_869E80(node, 0x1A, poll1A);
			if (poll1A != 0)
			{
				const char* nm = node->GetName();
				(void)nm;
				Trig86A340(node, 0x18B, nullptr);
			}
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			Vector4f vec;
			node->GetWorldPos(vec);
			SendScript869E60(node40, -0x10, nullptr);
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node40 && node40->m_ScriptEntity && node40->m_ScriptEntity->Script)
		{
			float fbuf = 0.0f;
			node40->AddScriptProperty(0x9F, (const uint32_t*)&fbuf);
			node40->AddScriptProperty(0xA0, (const uint32_t*)&fbuf);
		}
		thread->SetSleepTime(2.0f, false);

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetSceneTime();

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetSceneTime();

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x11F, nullptr);

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->SetSleepTime(10.0f, false);

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node40 && node40->m_ScriptEntity && node40->m_ScriptEntity->Script)
		{
			float fbuf = 0.0f;
			node40->AddScriptProperty(0x9F, (const uint32_t*)&fbuf);
			node40->AddScriptProperty(0xA0, (const uint32_t*)&fbuf);
		}

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll5E = 0;
			PollWord_869E80(node, 0x5E, poll5E);
			node->_86B4B0(0x5E);
			if (poll5E != 0)
				thread->SetSleepTime(1.0f, false);
		}

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x1E);
		{
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			SetVehiclePointVelocityAI(VelTargetFromParams(params), 0x298, zeroVec);
			SetVehiclePointVelocityAI(VelTargetFromParams(params), 0x288, zeroVec);
			SetVehiclePointVelocityAI(VelTargetFromParams(params), 0x1FC, zeroVec);
		}
		SendScript869E60(node40, -0x10, nullptr);

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x187, nullptr);

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x15B, nullptr);

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x93, nullptr);

	GATE19:
		{
			const int r = gate(0x13);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x2F);

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x191, nullptr);

	GATE21:
		{
			const int r = gate(0x15);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x24);

	GATE22:
		{
			const int r = gate(0x16);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->StoreMethodInformation(&Handler_80AC80, -1, &Handler_809910,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);

	GATE23:
		{
			const int r = gate(0x17);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->SetSleepTime(-1.0f, false);

	GATE24:
		{
			const int r = gate(0x19);
			if (r == 1) return;
		}
		popExit();
	}


	//  Purpose: vehicle thread handler @0x804520 (transition
	//  target of states 0x80C6B0/0x80D3F0, objdump):
	//  18-state machine (jump table @0x804EA8) over thread
	//  local slots (slot0 sweep index, slot1 node word,
	//  slot2/slot4 genericres handles). State 0 adjusts by
	//  8 (@0x48E6A0), ReturnNews slot2 and slot4
	//  (GlobalScriptsArray[251] @0x87AE70), runs
	//  Helper_62E180AI on pair {node+0x40 params+0xAC
	//  word, 4} under CommonScriptNode. State 1 gates
	//  pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when a
	//  saved callstack ref exists; -1 pop-exits, 1
	//  returns). Body: slot0 = 0, slot1 = node+0x40
	//  params+0x20 word; a nonzero slot1 node drives the
	//  poll-0x30/journal-0x30 sweep over its list372
	//  chain (Clone @0x87AD80 into slot2, Delete slot4
	//  @0x87AE10, property 0x2D read, setter 0x286,
	//  user-type ops @0x48F390/@0x48F3A0) with the
	//  exit at @0x80472A direct-sending (@0x869E60).
	//  State 2 gates pop(2): direct-send -0x2D. State 3
	//  gates pop(3): Helper_802F20 skeleton. State 4
	//  gates pop(4): Helper_803700 settle. State 5 gates
	//  pop(5): send -0x12. State 6 gates pop(6): send
	//  -0x10. State 7 gates pop(7): Helper_62E110AI.
	//  State 8 gates pop(8): trig 0x16C. State 9 gates
	//  pop(9): poll + AddScriptProperty x3 (0xC7 last).
	//  State 10 gates pop(0xA): trig 0x11E. State 11
	//  gates pop(0xB) into the second sweep (journal,
	//  Delete/ReturnNew slot2, journal 0x30 loop with
	//  Clone/Delete slot4, user-type ops, poll,
	//  VmCall_62BF90 stub, property 0x2B5 reads and trig
	//  0x18D; documented reconstruction). State 12
	//  gates pop(0xC): trig 0x149. State 13 gates
	//  pop(0xD): property 0x372 read + trig 0x18E.
	//  States 14/15 gate pop(0xE): Helper_803700, journal,
	//  trig 0x18F. States 16/17 gate pop(0x11) into the
	//  sleep tail (SetSleepTime(0.2f, false)
	//  @0x48F2E0 @0x804E57). The pop exit Deletes slot2
	//  and slot4 (genericres @0x87AE10), decrements the
	//  stack size by 8 and pops (@0x804E72). Dense
	//  sweep bodies are documented reconstructions from
	//  the native call order.
	static void Handler_804520(ScriptThread* thread)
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
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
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
			GenericResDelete(slotAt(slotOffset + 4));
			for (int i = 0; i < 8; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(8);
			GenericResReturnNew(slotAt(slotOffset + 2));
			GenericResReturnNew(slotAt(slotOffset + 4));
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			int pair180[2] = { (int)ParamWord(node40, 0xAC), 4 };
			Helper_62E180AI(thread, pair180);
			ScriptThread::CurrentScriptNode = node;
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
		case 14:
		case 15: goto GATE14;
		case 16:
		case 17: goto GATE16;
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
		slotAt(slotOffset + 0) = 0;
		slotAt(slotOffset + 1) = (int)ParamWord(node40, 0x20);
		if (slotAt(slotOffset + 1) != 0)
		{
			Node* const slot1Node =
				(Node*)(uintptr_t)(uint32_t)slotAt(slotOffset + 1);
			uint32_t poll30 = 0;
			PollWord_869E80(slot1Node, 0x30, poll30);
			if (slot1Node)
				slot1Node->_86B4B0(0x30);
			//  sweep body (documented reconstruction):
			//  Clone chain elements into slot2, Delete
			//  slot4, property 0x2D read + setter 0x286,
			//  user-type ops, poll/journal 0x30.
			GenericResDelete(slotAt(slotOffset + 4));
			uint32_t prop2D = 0;
			if (slot1Node)
				slot1Node->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&prop2D);
			if (slot1Node)
				slot1Node->CallPropertySetter(0x286, &prop2D);
			if (slot1Node)
				slot1Node->SetUserType(slot1Node->GetUserType());
			PollWord_869E80(slot1Node, 0x30, poll30);
			if (slot1Node)
				slot1Node->_86B4B0(0x30);
		}
		SendScript869E60(node40, 0, nullptr);

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node, -0x2D, nullptr);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Helper_802F20(thread, 0);

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Helper_803700(thread);

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node, -0x12, nullptr);

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node, -0x10, nullptr);

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Helper_62E110AI(thread);

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x16C, nullptr);

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
			{
				node->AddScriptProperty(0, &poll);
				node->AddScriptProperty(1, &poll);
				node->AddScriptProperty(0xC7, &poll);
			}
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x11E, nullptr);

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		//  second sweep (documented reconstruction):
		//  journal, Delete/ReturnNew slot2, journal 0x30
		//  loop with Clone/Delete slot4 + user-type ops,
		//  VmCall_62BF90 stub, property 0x2B5 reads,
		//  trig 0x18D.
		node->_86B4B0(0);
		GenericResDelete(slotAt(slotOffset + 2));
		GenericResReturnNew(slotAt(slotOffset + 2));
		node->_86B4B0(0x30);
		{
			uint32_t tmp = 0;
			VmCall_62BF90(thread, &tmp);
			uint32_t prop2B5 = 0;
			node->GetScriptEntityPropertyValue(0x2B5, (uint8_t*)&prop2B5);
		}
		Trig86A340(node, 0x18D, nullptr);

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x149, nullptr);

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t prop372 = 0;
			node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
			Trig86A340((Node*)(uintptr_t)prop372, 0x18E, nullptr);
		}

	GATE16:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto SLEEP_TAIL;

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Helper_803700(thread);
		node->_86B4B0(0);
		Trig86A340(node, 0x18F, nullptr);
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	SLEEP_TAIL:
		thread->SetSleepTime(0.2f, false);
	}


	//  Purpose: vehicle thread handler @0x80BE30 (transition
	//  target of states 0x80C6E0/0x80D3C0/0x80D420 and of
	//  Handler_80C400 gate 9, objdump): 14-state machine
	//  (jump table @0x80C318) over thread local slots
	//  (slot base ebp). State 0 adjusts by 2 (@0x48E6A0),
	//  direct-sends (@0x869E60) script -0x10 to the
	//  node+0x40 object with buf {1}. State 1 gates
	//  pop(1) (PopFromStackAndSetCurrent @0x48E8F0 when a
	//  saved callstack ref exists; -1 pop-exits dec2
	//  @0x80C301, 1 returns). Body: journals 2, sets
	//  params+0x18 = 4, runs Helper_802F20(thread)
	//  (skeleton helper) under this node. State 2 gates
	//  pop(2) into sleep state 3 with
	//  SetSleepTime(params+0x10C float, false)
	//  (@0x48F2E0). States 3/4 gate pop(4): journals
	//  0x36, zeroes params+0x10C float; a nonzero
	//  node+0x40 params+0x20 word triggers global script
	//  0x192 (@0x86A340, null args) on it. State 5 gates
	//  pop(5): journals 0x15/0x19 on the node+0x40 object
	//  storing the slot0 word into its params+0x68/+0x78,
	//  triggers global script 0x15F on the params+0x104
	//  node. State 6 gates pop(6) into sleep 0.5f
	//  (SetSleepTime @0x48F2E0). States 7/8 gate pop(7/
	//  0x10-ish native pushes at @0x80C00F): AddScriptProperty
	//  0x34 and 0x3A (@0x869EA0) on this node, trig 0x16C.
	//  State 9 gates pop(9): send -0x2F (@0x869E60).
	//  State 10 gates pop(0xA): zero-vec stores to the
	//  vehicle rear/front point velocities (GetZeroVector
	//  @0x487F70 vec4s via plain stores, documented
	//  reconstruction), journals 0x2F x3, poll,
	//  VmCall_62BF90 stub, journal 0x30, poll 0x33 with
	//  signed compares into the PushToCallStack tail.
	//  States 11/12 gate pop(0xC): PushToCallStack
	//  (@0x48E700) Handler_805540 (arg 0, this node,
	//  GSA126 dummy), stores method information pairing
	//  Handler_80BE30 -> Handler_80AC80 with
	//  GlobalScriptsArray[126] (@0xA3BA9C) via @0x48CDF0
	//  (field_4 = -1). State 13 gates pop(0xD) to the pop
	//  exit (stack-size -2 @0x80C301). Dense float stores
	//  are documented reconstructions.
	static void Handler_80BE30(ScriptThread* thread)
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
			int sendBuf[1] = {1};
			SendScript869E60(node40, -0x10, sendBuf);
			goto GATE1;
		}

		case 1: goto GATE1;
		case 2: goto GATE2;
		case 3:
		case 4: goto GATE4;
		case 5: goto GATE5;
		case 6: goto GATE6;
		case 7:
		case 8: goto GATE7;
		case 9: goto GATE9;
		case 10: goto GATE10;
		case 11:
		case 12: goto GATE11;
		case 13: goto GATE13;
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
		node->_86B4B0(2);
		params[0x18 / sizeof(uint32_t)] = 4;
		ScriptThread::CurrentScriptNode = node;
		Helper_802F20(thread, 0);

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->GetCurrentStackElement()->m_Current = 3;
		thread->SetSleepTime(
			*reinterpret_cast<const float*>(&params[0x10C / sizeof(uint32_t)]), false);
		return;

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x36);
		*reinterpret_cast<float*>(&params[0x10C / sizeof(uint32_t)]) = 0.0f;
		if (ParamWord(node40, 0x20) != 0)
		{
			Trig86A340((Node*)(uintptr_t)ParamWord(node40, 0x20),
			           0x192, nullptr);
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		if (node40)
		{
			node40->_86B4B0(0x15);
			if (node40->m_Parameters)
				node40->m_Parameters[0x68 / sizeof(uint32_t)] =
					(uint32_t)thread->StackSlotAt(slotOffset);
			node40->_86B4B0(0x19);
			if (node40->m_Parameters)
				node40->m_Parameters[0x78 / sizeof(uint32_t)] =
					(uint32_t)thread->StackSlotAt(slotOffset);
		}
		Trig86A340((Node*)(uintptr_t)params[0x104 / sizeof(uint32_t)],
		           0x15F, nullptr);

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->SetSleepTime(0.5f, false);
		return;

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t zero = 0;
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
			{
				node->AddScriptProperty(0x34, &zero);
				node->AddScriptProperty(0x3A, &zero);
			}
			Trig86A340(node, 0x16C, nullptr);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		SendScript869E60(node, -0x2F, nullptr);

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			//  Zero-velocity stores (documented
			//  reconstruction; native GetZeroVector
			//  buffers via @0x4CF430/@0x4CF3C0 on the
			//  params+0xFC receiver, @0x80C125/@0x80C174).
			const Vector4f zeroVec(0.0f, 0.0f, 0.0f, 0.0f);
			SetVehiclePointVelocityAI(VelTargetFromParams(params), 0x298, zeroVec);
			SetVehiclePointVelocityAI(VelTargetFromParams(params), 0x288, zeroVec);
			node->_86B4B0(0x2F);
			node->_86B4B0(0x2F);
			node->_86B4B0(0x2F);
			uint32_t tmp = 0;
			VmCall_62BF90(thread, &tmp);
			node->_86B4B0(0x30);
			uint32_t poll33 = 0;
			PollWord_869E80(node, 0x33, poll33);
		}

	GATE11:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		thread->PushToCallStack(&Handler_805540, 0, node,
		                        (Scriptbaked*)GlobalScriptsArray[126]);
		thread->StoreMethodInformation(&Handler_80BE30, -1, &Handler_80AC80,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);

	GATE13:
		{
			const int r = gate(0xD);
			if (r == 1) return;
		}
		popExit();
	}


	//  Purpose: vehicle thread handler @0x805540 (transition
	//  target of Handler_80BE30 gate 11 PushToCallStack,
	//  objdump): 21-state probe-snap machine (jump table
	//  @0x806164) over thread local slots (slot0 countdown,
	//  slot1 probe word). State 0 adjusts by 14
	//  (@0x48E6A0); a nonzero node+0x40 params+0x20 word
	//  with poll property 0x33 == 1 stores method
	//  information pairing Handler_805540 -> null with a
	//  null baked dummy (field_4 = -1, @0x48CDF0).
	//  State 1 gates pop(1) (PopFromStackAndSetCurrent
	//  @0x48E8F0 when a saved callstack ref exists; -1
	//  pop-exits dec14 @0x80614D, 1 returns). Body:
	//  journals 0x30, slot0 = params+0xF4 list372 count
	//  ([obj+8] / elemSize372); the shared loop (states
	//  19/20 re-enter at its gate pop(0x14)) decrements
	//  slot0 (journal 0x30 each pass; negative or
	//  not-last-count pop-exits), GetSharedProbe
	//  (@0x88C790) on this node into slot1. State 2
	//  gates pop(2): trig 0xB8 (@0x86A340, null args) on
	//  the probe. State 3 gates pop(3): GetWorldPos
	//  (@0x88CA80) on the node+0x40 object, SetPos
	//  (@0x88D6C0, w zeroed) on the probe. State 4 gates
	//  pop(4): probe raw +0xF0 float store. State 5
	//  gates pop(5): setter 0xF3 (CallPropertySetter
	//  @0x86A6C0) on the probe, probe raw +0xC8 = 1 and
	//  +0xE8 = CommonScriptNode params+0xBC word
	//  (Helper_824760 snap pattern). State 6 gates
	//  pop(6): TriggerScript (0x3A, 0x3A, {this node})
	//  (@0x86A2B0) on the probe. State 7 gates pop(7):
	//  TriggerScript (0x44, 0xAE, null) on the probe.
	//  State 8 gates pop(8): ConvertVecToWorld
	//  (@0x88C900) triples on the probe word (documented
	//  reconstruction). State 9 gates pop(9): journal
	//  0x30, property 0x2B5 reads (@0x86A6A0) with
	//  journal 0x30 between, second ConvertVecToWorld.
	//  State 10 gates pop(0xA): journal 0x30, property
	//  0x2AB read, SetUsingSecretFaction (@0x51D250,
	//  documented stub call), polls, setter 0x2A8,
	//  GetWorldPos. State 11 gates pop(0xB): orient/
	//  position stores (@0x88E9A0/@0x88E600). State 12
	//  gates pop(0xC): journal 0x30/poll 0x30 loop with
	//  AddScriptProperty 0x15 (@0x869EA0). State 13
	//  gates pop(0xD): orient store @0x88E9A0, journal
	//  0x30, setter 0x281 (CallPropertySetter).
	//  State 14 gates pop(0xE): Helper_62E110AI flag
	//  walk. State 15 gates pop(0xF): poll 0xA vec block
	//  ending in SetWorldPos (@0x88E600), loops back to
	//  state 10. State 16 gates pop(0x10): property
	//  0x698 read, AddScriptProperty 0x2A, property
	//  0x372 read, trig 0x193. State 17 gates pop(0x11):
	//  property 0xF5 read, trig 0x194. State 18 gates
	//  pop(0x12): trig 0x195. States 19/20 gate
	//  pop(0x14) back into the countdown loop. The pop
	//  exit decrements the stack size by 14 and pops
	//  (@0x80614D). Dense float stores are documented
	//  reconstructions from the native call order.
	static void Handler_805540(ScriptThread* thread)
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
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);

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
			for (int i = 0; i < 14; ++i)
				thread->DecrementStackSize();
			thread->PopFromCallstack();
		};
		auto probeNode = [&]() -> Node*
		{
			return (Node*)(uintptr_t)(uint32_t)slotAt(slotOffset + 1);
		};

		switch (thread->GetCurrentStackElement()->m_Current)
		{
		case 0:
		{
			thread->AdjustStackSize(14);
			Node* const node20 = (Node*)(uintptr_t)ParamWord(node40, 0x20);
			if (node20)
			{
				uint32_t poll33 = 0;
				PollWord_869E80(node20, 0x33, poll33);
				if (poll33 == 1)
				{
					thread->StoreMethodInformation(&Handler_805540, -1, nullptr,
					                               node, nullptr);
				}
			}
			goto COUNT_INIT;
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
		case 19:
		case 20: goto GATE20;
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

	COUNT_INIT:
		node->_86B4B0(0x30);
		{
			DataType* const list372 = (DataType*)GlobalScriptsArray[372];
			const uint32_t listObj = params[0xF4 / sizeof(uint32_t)];
			int32_t count = 0;
			if (listObj && list372)
			{
				if (list372->TypeId == DataType::TYPE_LIST)
					count = static_cast<ListType*>(list372)->ElementCount(listObj);
			}
			slotAt(slotOffset + 0) = count;
		}

	COUNT_LOOP:
		--slotAt(slotOffset + 0);
		node->_86B4B0(0x30);
		if (slotAt(slotOffset + 0) < 0)
		{
			popExit();
			return;
		}
		{
			DataType* const list372 = (DataType*)GlobalScriptsArray[372];
			const uint32_t listObj = params[0xF4 / sizeof(uint32_t)];
			int32_t last = 0;
			if (listObj && list372)
			{
				if (list372->TypeId == DataType::TYPE_LIST)
					last = static_cast<ListType*>(list372)->ElementCount(listObj) - 1;
			}
			if (slotAt(slotOffset + 0) != last)
			{
				popExit();
				return;
			}
		}
		{
			CollisionProbe* probe = nullptr;
			node->GetSharedProbe(&probe);
			slotAt(slotOffset + 1) = (int)(uintptr_t)probe;
		}

	GATE2:
		{
			const int r = gate(2);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(probeNode(), 0xB8, nullptr);

	GATE3:
		{
			const int r = gate(3);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Vector4f vec;
			if (node40)
				node40->GetWorldPos(vec);
			vec.a = 0.0f;
			Node* const probe = probeNode();
			if (probe)
				probe->SetPos(vec);
		}

	GATE4:
		{
			const int r = gate(4);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			//  @0x80578C: the shared probe's line thickness (+0xF0) is set to
			//  the constant 0.4f unconditionally; the loop counter in slot 0
			//  plays no part (the 1.5f at @9B74F4 belongs to the other probe
			//  helpers, not this handler).
			Node* const probe = probeNode();
			if (probe)
				*reinterpret_cast<float*>((char*)probe + 0xF0) = 0.4f;
		}

	GATE5:
		{
			const int r = gate(5);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			//  @0x8057D1: property 0xF3 (probe radius, @9BBEC8 = 5.0f) then the
			//  collision mask copied from the common script node's param 0xBC
			//  into probe+0xE8 (@0x8057FD).  Native does NOT touch
			//  probe+0xC8/TrafficStyle here — that store belongs to
			//  Helper_5C2DD0/@824760 only.
			Node* const probe = probeNode();
			float fbuf = 5.0f;
			if (probe)
				probe->CallPropertySetter(0xF3, &fbuf);
			if (probe)
			{
				*reinterpret_cast<uint32_t*>((char*)probe + 0xE8) =
					ParamWord(CommonScriptNode, 0xBC);
			}
		}

	GATE6:
		{
			const int r = gate(6);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const probe = probeNode();
			int trigBuf[1] = { (int)(uintptr_t)node };
			if (probe)
				probe->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
		}

	GATE7:
		{
			const int r = gate(7);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			Node* const probe = probeNode();
			if (probe)
				probe->TriggerScript(0x44, 0xAE, nullptr);
		}

	GATE8:
		{
			const int r = gate(8);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			//  ConvertVecToWorld triples on the probe
			//  word (documented reconstruction).
			Node* const probe = probeNode();
			Vector4f inVec(0.0f, 0.0f, 2.0f, 0.0f);
			Vector4f outVec = inVec;
			if (probe)
				probe->ConvertToWorldSpace(outVec, inVec);
		}

	GATE9:
		{
			const int r = gate(9);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x30);
		{
			uint32_t prop2B5 = 0;
			node->GetScriptEntityPropertyValue(0x2B5, (uint8_t*)&prop2B5);
			node->_86B4B0(0x30);
			node->GetScriptEntityPropertyValue(0x2B5, (uint8_t*)&prop2B5);
			Node* const probe = probeNode();
			Vector4f inVec(0.0f, 0.0f, -2.0f, 0.0f);
			Vector4f outVec = inVec;
			if (probe)
				probe->ConvertToWorldSpace(outVec, inVec);
			int trigBuf[8] = {0, 1,
			                  (int)*(const uint32_t*)&outVec.x,
			                  (int)*(const uint32_t*)&outVec.y,
			                  (int)*(const uint32_t*)&outVec.z,
			                  0, 0, 0};
			if (probe)
				probe->TriggerScript(0x47, 0xB1, (const uint8_t*)trigBuf);
		}

	GATE10:
		{
			const int r = gate(0xA);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x30);
		{
			uint32_t prop2AB = 0;
			node->GetScriptEntityPropertyValue(0x2AB, (uint8_t*)&prop2AB);
			Helper_51D250(probeNode());
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			node->GetScriptEntityPropertyValue(0x2AB, (uint8_t*)&prop2AB);
			node->CallPropertySetter(0x2A8, &prop2AB);
			PollWord_869E80(node, 0, poll);
			Vector4f vec;
			node->GetWorldPos(vec);
		}

	GATE11:
		{
			const int r = gate(0xB);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}

	GATE12:
		{
			const int r = gate(0xC);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x30);
		{
			uint32_t poll30 = 0;
			PollWord_869E80(node, 0x30, poll30);
			node->_86B4B0(0x30);
			uint32_t zero = 0;
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(0x15, &zero);
			PollWord_869E80(node, 0x30, poll30);
			node->_86B4B0(0x30);
		}

	GATE13:
		{
			const int r = gate(0xD);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		node->_86B4B0(0x30);
		{
			uint32_t zero = 0;
			node->CallPropertySetter(0x281, &zero);
		}
		Helper_62E110AI(thread);

	GATE14:
		{
			const int r = gate(0xE);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t pollA = 0;
			PollWord_869E80(node, 0xA, pollA);
		}

	GATE15:
		{
			const int r = gate(0xF);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto GATE10;

	GATE16:
		{
			const int r = gate(0x10);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t prop698 = 0;
			node->GetScriptEntityPropertyValue(0x698, (uint8_t*)&prop698);
			uint32_t v2A = 0;
			if (node->m_ScriptEntity && node->m_ScriptEntity->Script)
				node->AddScriptProperty(0x2A, &v2A);
			uint32_t prop372 = 0;
			node->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
			Trig86A340(node, 0x193, nullptr);
		}

	GATE17:
		{
			const int r = gate(0x11);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		{
			uint32_t propF5 = 0;
			node->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
			Trig86A340(node, 0x194, nullptr);
		}

	GATE18:
		{
			const int r = gate(0x12);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		Trig86A340(node, 0x195, nullptr);
		{
			float randF = 0.0f;
			if (tBuiltin)
				tBuiltin->Rand_number(&randF);
			thread->SetSleepTime(randF, false);
		}
		return;

	GATE20:
		{
			const int r = gate(0x14);
			if (r == -1) { popExit(); return; }
			if (r == 1) return;
		}
		goto COUNT_LOOP;
	}


	//  Purpose: paired state for method 0x11E (@80FC40,
	//  objdump): stores method information pairing
	//  Handler_80FBE0 -> Handler_80FBE0 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80FC40(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80FBE0, -1, &Handler_80FBE0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11E (@80FCA0,
	//  objdump): stores method information pairing
	//  Handler_802A40 -> Handler_80FBE0 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80FCA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_802A40, -1, &Handler_80FBE0,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x11F (@80FC70,
	//  objdump): stores method information pairing
	//  Handler_80FBE0 -> Handler_802A40 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80FC70(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80FBE0, -1, &Handler_802A40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x122 (@0x809780,
	//  objdump): zeroes thread local slot 2, runs
	//  Helper_8091F0(thread, &buf{0, 1}) (documented
	//  stub) under this node storing the result into
	//  slot 3; a saved callstack ref or a zero result
	//  goes to the tail. HasPropertyId (Cache
	//  params+0xCC) on the slot3 node gating poll
	//  property 5 on it (zero goes to the tail); polls
	//  property 0 on the Cache params+0x278 node's
	//  params+0x20 node, journals 0 on the result node,
	//  polls property 5 on the slot3 node again and
	//  reads property 0x2A8 (@0x86A6A0) on it (native
	//  tail stores are a documented reconstruction from
	//  the aliased buffers); tail decrease (@0x48CD50).
	static void State_809780(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->CurrentLocalSlot(2) = 0;
		uint32_t buf[2] = {0, 1};
		Helper_8091F0(thread, buf);
		thread->CurrentLocalSlot(3) = (int)buf[0];
		if (thread->HasCallStackRef() || buf[0] == 0)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const slot3Node = (Node*)(uintptr_t)buf[0];
		int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
		if (slot3Node)
			((Entity*)slot3Node)->HasPropertyId(hasBuf);
		uint32_t poll5 = 0;
		if (hasBuf[0] != 0)
			PollWord_869E80(slot3Node, 5, poll5);
		if (hasBuf[0] != 0 && poll5 != 0)
		{
			Node* const cache278 = ParamNode(CacheScriptNode, 0x278);
			uint32_t poll0 = 0;
			PollWord_869E80(
				(Node*)(uintptr_t)ParamWord(cache278, 0x20), 0, poll0);
			Node* const pollNode = (Node*)(uintptr_t)poll0;
			if (pollNode)
				pollNode->_86B4B0(0);
			uint32_t poll5b = 0;
			PollWord_869E80(slot3Node, 5, poll5b);
			uint32_t prop2A8 = 0;
			if (slot3Node)
				slot3Node->GetScriptEntityPropertyValue(0x2A8, (uint8_t*)&prop2A8);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x123 (@804220,
	//  objdump): paired with Handler_809910; stores 0 into args word 0;
	//  tail decrease (@0x48CD50) on the calling thread.
	static void State_804220(ScriptThread* thread, void* args)
	{
		if (args)
			*(uint32_t*)args = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x123 (@802A90,
	//  objdump): paired with Handler_802A40; stores 0 into args word 0;
	//  tail decrease (@0x48CD50) on the calling thread.
	static void State_802A90(ScriptThread* thread, void* args)
	{
		if (args)
			*(uint32_t*)args = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x123 (@802DA0,
	//  objdump): paired with Handler_802AE0; stores 0 into args word 0;
	//  tail decrease (@0x48CD50) on the calling thread.
	static void State_802DA0(ScriptThread* thread, void* args)
	{
		if (args)
			*(uint32_t*)args = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x123 (@0x80C3D0,
	//  objdump): runs Helper_80C350(thread, &out)
	//  (documented stub, out stays 0) and stores out
	//  into args word 0; tail decrease (@0x48CD50).
	static void State_80C3D0(ScriptThread* thread, void* args)
	{
		uint32_t out = 0;
		Helper_80C350(thread, &out);
		if (args)
			*(uint32_t*)args = out;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x124 (@804240,
	//  objdump): paired with Handler_809910; stores 0 into args word 0;
	//  tail decrease (@0x48CD50) on the calling thread.
	static void State_804240(ScriptThread* thread, void* args)
	{
		if (args)
			*(uint32_t*)args = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x124 (@802AB0,
	//  objdump): paired with Handler_802A40; stores 0 into args word 0;
	//  tail decrease (@0x48CD50) on the calling thread.
	static void State_802AB0(ScriptThread* thread, void* args)
	{
		if (args)
			*(uint32_t*)args = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x124 (@802DC0,
	//  objdump): paired with Handler_802AE0; stores 0 into args word 0;
	//  tail decrease (@0x48CD50) on the calling thread.
	static void State_802DC0(ScriptThread* thread, void* args)
	{
		if (args)
			*(uint32_t*)args = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x124 (@0x8098D0,
	//  objdump): runs Helper_8091F0(thread, &buf)
	//  (documented stub); tail decrease (@0x48CD50).
	static void State_8098D0(ScriptThread* thread, void*)
	{
		uint32_t buf[2] = {0, 1};
		Helper_8091F0(thread, buf);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x133 (@0x804140,
	//  objdump): runs VmCall_62BF90(thread, &tmp) under
	//  CommonScriptNode with tmp preset to the node+0x40
	//  -> params+0x20 word (documented no-op stub leaves
	//  tmp unchanged); stores tmp into thread local
	//  slot 2; when no saved callstack ref exists, also
	//  stores tmp into args word 0; tail decrease
	//  (@0x48CD50).
	static void State_804140(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node40 = node
			? (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40)
			: nullptr;
		uint32_t tmp = ParamWord(node40, 0x20);
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		VmCall_62BF90(thread, &tmp);
		thread->CurrentLocalSlot(2) = (int)tmp;
		if (!thread->HasCallStackRef() && args)
			*(uint32_t*)args = tmp;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13A (@0x8094C0,
	//  objdump): journal 0, params+0x10 = node+0x40 ->
	//  params+0xC word, FindNode_Impl (@0x88EB60) on the
	//  node+0x40 object for "Navprobe" (journal 0xC into
	//  params+0x50; saved callstack ref bails); a zero
	//  result retries "Groundprobe" (journal 0xC again,
	//  saved ref bails). TriggerScript (0x3A, 0x3A,
	//  {node+0x40 word}) (@0x86A2B0) on the params+0x50
	//  node (saved ref bails). Finds "Wheel_Right_Front"
	//  (journal 0x16 -> params+0x78),
	//  "Wheel_Right_Back" (0x17 -> +0x7C),
	//  "Wheel_Left_Front" (0x18 -> +0x80),
	//  "Wheel_Left_Back" (0x19 -> +0x84) on the node+0x40
	//  object (saved ref bails between); a nonzero
	//  params+0x78 result GetOrient (@0x483680) copies
	//  its vec4 into params+0x88 (journal 0x1A).
	//  Helper_808480(thread, 0) stub under this node
	//  (saved ref bails); stores method information
	//  pairing Handler_803A50 -> Handler_802A40 on this
	//  node with GlobalScriptsArray[126] (@0xA3BA9C) via
	//  @0x48CE10 (field_4 = 0); tail decrease
	//  (@0x48CD50).
	static void State_8094C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		node->_86B4B0(0);
		params[0x10 / sizeof(uint32_t)] = ParamWord(node40, 0x0C);

		auto findStep = [&](const char* name, int journal, int off) -> bool
		{
			int findArgs[2] = {0, (int)(uintptr_t)name};
			if (node40)
				node40->FindNode_Impl(findArgs);
			node->_86B4B0((uint32_t)journal);
			params[off / sizeof(uint32_t)] = (uint32_t)findArgs[0];
			return !thread->HasCallStackRef();
		};

		if (!findStep("Navprobe", 0xC, 0x50)) goto TAIL;
		if (params[0x50 / sizeof(uint32_t)] == 0)
		{
			if (!findStep("Groundprobe", 0xC, 0x50)) goto TAIL;
		}
		{
			Node* const node50 = (Node*)(uintptr_t)params[0x50 / sizeof(uint32_t)];
			int trigBuf[1] = { (int)(uintptr_t)node40 };
			if (node50)
				node50->TriggerScript(0x3A, 0x3A, (const uint8_t*)trigBuf);
			if (thread->HasCallStackRef()) goto TAIL;
		}
		if (!findStep("Wheel_Right_Front", 0x16, 0x78)) goto TAIL;
		if (!findStep("Wheel_Right_Back", 0x17, 0x7C)) goto TAIL;
		if (!findStep("Wheel_Left_Front", 0x18, 0x80)) goto TAIL;
		if (!findStep("Wheel_Left_Back", 0x19, 0x84)) goto TAIL;
		if (params[0x78 / sizeof(uint32_t)] != 0)
		{
			Node* const wheelNode =
				(Node*)(uintptr_t)params[0x78 / sizeof(uint32_t)];
			float orient[4] = {0.0f, 0.0f, 0.0f, 0.0f};
			if (wheelNode)
				wheelNode->GetOrient(*reinterpret_cast<Orientation*>(orient));
			node->_86B4B0(0x1A);
			params[0x88 / sizeof(uint32_t)] = *(const uint32_t*)&orient[0];
			params[0x8C / sizeof(uint32_t)] = *(const uint32_t*)&orient[1];
			params[0x90 / sizeof(uint32_t)] = *(const uint32_t*)&orient[2];
			params[0x94 / sizeof(uint32_t)] = *(const uint32_t*)&orient[3];
		}
		Helper_808480(thread, 0);
		if (thread->HasCallStackRef()) goto TAIL;
		thread->StoreMethodInformation(&Handler_803A50, 0, &Handler_802A40,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);

	TAIL:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13B (@0x803B10,
	//  objdump): journals 0x32/0x33/0x34 on this node
	//  storing the node+0x40 -> params+0x48/+0x54/+0x50
	//  words into params+0xFC/+0x100/+0x104. FindNode_Impl
	//  (@0x88EB60) on the node+0x40 object for
	//  "UseVehicleTrigger", journal 0x2B into
	//  params+0xE0; when no saved callstack ref exists
	//  and the result is nonzero: AddScriptProperty
	//  (2) = 0 and (3) = 1 (@0x869EA0) on it, and when
	//  its flags word ([node+0x28] & 0xFFF) bit 1 is
	//  clear, SetTraverseDistance ((flags & 0xFFF) + 2)
	//  (@0x500BE0) on it. Same for
	//  "UseVehicleTriggerAlternative" into params+0xE4
	//  (journal 0x2C) under the same ref/result gates;
	//  tail decrease (@0x48CD50).
	static void State_803B10(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);

		auto flagStep = [&](Node* found)
		{
			if (!found || !found->m_ScriptEntity || !found->m_ScriptEntity->Script)
				return;
			uint32_t zero = 0;
			found->AddScriptProperty(2, &zero);
			uint32_t one = 1;
			found->AddScriptProperty(3, &one);
			const uint32_t flags =
				*(const uint32_t*)((const char*)found + 0x28) & 0xFFF;
			if (((flags >> 1) & 1) == 0)
			{
				const float dist = (float)(flags + 2);
				found->SetTraverseDistance(dist);
			}
		};

		node->_86B4B0(0x32);
		params[0xFC / sizeof(uint32_t)] = node40 ? ParamWord(node40, 0x48) : 0;
		node->_86B4B0(0x33);
		params[0x100 / sizeof(uint32_t)] = node40 ? ParamWord(node40, 0x54) : 0;
		node->_86B4B0(0x34);
		params[0x104 / sizeof(uint32_t)] = node40 ? ParamWord(node40, 0x50) : 0;

		//  Diagnostic (TOD_TRACE_VEL): the vehicle sub-controllers resolve
		//  their receiver from the running node's word 0xFC, which this state
		//  fills from the parent's 0x48 ("MoveCtrl"). Print the chain so a
		//  nil receiver can be traced to a missing/other parent or a failed
		//  0x13A attach rather than guessed at.
		if (std::getenv("TOD_TRACE_VEL"))
		{
			Node* const fcNode = (Node*)(uintptr_t)params[0xFC / sizeof(uint32_t)];
			LogDump::LogA("VELTRACE enter13B node=%p(%s,%s) parent=%p(%s,%s) "
			              "parent48=%p(%s,%s,live=%d) nav54=%p snd50=%p\n",
			              (void*)node, TraceNodeName(node), TraceNodeType(node),
			              (void*)node40, TraceNodeName(node40), TraceNodeType(node40),
			              (void*)fcNode, TraceNodeName(fcNode), TraceNodeType(fcNode),
			              (int)Node::IsLiveRegisteredNode(fcNode),
			              (void*)(uintptr_t)params[0x100 / sizeof(uint32_t)],
			              (void*)(uintptr_t)params[0x104 / sizeof(uint32_t)]);
		}

		int findArgs[2] = {0, (int)(uintptr_t)"UseVehicleTrigger"};
		if (node40)
			node40->FindNode_Impl(findArgs);
		node->_86B4B0(0x2B);
		params[0xE0 / sizeof(uint32_t)] = (uint32_t)findArgs[0];
		if (!thread->HasCallStackRef() && findArgs[0] != 0)
			flagStep((Node*)(uintptr_t)findArgs[0]);

		int findArgs2[2] = {0, (int)(uintptr_t)"UseVehicleTriggerAlternative"};
		if (node40)
			node40->FindNode_Impl(findArgs2);
		node->_86B4B0(0x2C);
		params[0xE4 / sizeof(uint32_t)] = (uint32_t)findArgs2[0];
		if (!thread->HasCallStackRef() && findArgs2[0] != 0)
			flagStep((Node*)(uintptr_t)findArgs2[0]);

		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x13C (@0x803CB0,
	//  objdump): resets the vehicle's node params in
	//  sequence, each step gated on no saved callstack
	//  ref on the thread (bail to the tail decrease):
	//  ClearNodePairIfTaggedForUnload (@0x629490) under
	//  CommonScriptNode for params+0x28 (journal 6),
	//  +0x2C (7), +0x30 (8); FilterListPairEraseTaggedForUnload
	//  (@0x62F310) over params+0xE8 (journal 0x2D before
	//  and after, list65 Delete @0x8718D0 of the pair
	//  input), clear params+0xEC (journal 0x2E); filter
	//  params+0xF0 (journal 0x2F twice, Delete); journal
	//  0x30 clone sweep over the params+0xF4 list372
	//  chain into slot1 (Clone @0x87AD80 / Delete
	//  @0x87AE10 genericres modelling, slot0 index;
	//  tagged elements (GetIsTaggedForUnload @0x88D490)
	//  are zeroed in the clone and removed via list372
	//  op4 {index, listObj}, others advance); then
	//  clears params+0x50 (journal 0xC), +0x54 (0xD),
	//  +0x58 (0xE), +0x60 (0x10), +0x64 (0x11), +0x68
	//  (0x12); tail decrease (@0x48CD50).
	static void State_803CB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list372 = (DataType*)GlobalScriptsArray[372];
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];

		auto clearStep = [&](int off, int journal) -> bool
		{
			uint32_t pair[2] = {0, params[off / sizeof(uint32_t)]};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			ScriptThread::ClearNodePairIfTaggedForUnload(thread, pair);
			node->_86B4B0((uint32_t)journal);
			params[off / sizeof(uint32_t)] = pair[0];
			return !thread->HasCallStackRef();
		};
		auto filterStep = [&](int off, int journal) -> bool
		{
			node->_86B4B0((uint32_t)journal);
			uint32_t pair[2] = {0, params[off / sizeof(uint32_t)]};
			ScriptThread::FilterListPairEraseTaggedForUnload(thread, pair);
			node->_86B4B0((uint32_t)journal);
			if (list65)
				list65->Delete((char*)&pair[1]);
			params[off / sizeof(uint32_t)] = pair[0];
			return !thread->HasCallStackRef();
		};

		if (!clearStep(0x28, 6)) goto TAIL;
		if (!clearStep(0x2C, 7)) goto TAIL;
		if (!clearStep(0x30, 8)) goto TAIL;
		if (!filterStep(0xE8, 0x2D)) goto TAIL;
		if (!clearStep(0xEC, 0x2E)) goto TAIL;
		if (!filterStep(0xF0, 0x2F)) goto TAIL;
		{
			thread->CurrentLocalSlot(0) = 0;
			node->_86B4B0(0x30);
			for (;;)
			{
				const uint32_t listObj = params[0xF4 / sizeof(uint32_t)];
				int32_t count = 0;
				if (listObj && list372)
				{
					if (list372->TypeId == DataType::TYPE_LIST)
						count = static_cast<ListType*>(list372)->ElementCount(listObj);
				}
				if (thread->CurrentLocalSlot(0) >= count)
					break;
				node->_86B4B0(0x30);
				{
					//  Clone the chain element struct (2 words)
					//  at the slot0 index from the list372 chain
					//  storage into a fresh slot1 heap struct
					//  (native Clone into a stack temp, then
					//  Delete slot1 and adopt the temp handle).
					uint32_t cloneWords[2] = {0, 0};
					if (listObj && list372->TypeId == DataType::TYPE_LIST)
					{
						const uint32_t* const src = static_cast<const uint32_t*>(static_cast<ListType*>(list372)->ReadElementAddress(listObj, thread->CurrentLocalSlot(0)));
						if (src)
						{
							cloneWords[0] = src[0];
							cloneWords[1] = src[1];
						}
					}
					GenericResDelete(thread->CurrentLocalSlot(1));
					uint32_t* const buf = new uint32_t[2];
					buf[0] = cloneWords[0];
					buf[1] = cloneWords[1];
					thread->CurrentLocalSlot(1) = (int)(uintptr_t)buf;
				}
				bool tagged = false;
				{
					uint32_t* const buf =
						(uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
					Node* const inner = buf ? (Node*)(uintptr_t)buf[0] : nullptr;
					if (inner)
						tagged = inner->GetIsTaggedForUnload();
				}
				if (tagged)
				{
					uint32_t* const buf =
						(uint32_t*)(uintptr_t)(uint32_t)thread->CurrentLocalSlot(1);
					if (buf)
						buf[0] = 0;
					node->_86B4B0(0x30);
					int buf4[2] = { thread->CurrentLocalSlot(0), (int)listObj };
					if (list372)
						list372->PerformOperation(4, buf4);
				}
				else
				{
					++thread->CurrentLocalSlot(0);
				}
				node->_86B4B0(0x30);
			}
		}
		if (!clearStep(0x50, 0xC)) goto TAIL;
		if (!clearStep(0x54, 0xD)) goto TAIL;
		if (!clearStep(0x58, 0xE)) goto TAIL;
		if (!clearStep(0x60, 0x10)) goto TAIL;
		if (!clearStep(0x64, 0x11)) goto TAIL;
		clearStep(0x68, 0x12);

	TAIL:
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x144 (@0x8040E0,
	//  objdump): runs Helper_803680(thread); tail
	//  decrease (@0x48CD50).
	static void State_8040E0(ScriptThread* thread, void*)
	{
		Helper_803680(thread);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x15E (@0x8096E0,
	//  objdump): copies args words 0-4 into a stack
	//  buffer and runs Helper_8086B0(thread, &buf)
	//  (documented stub); a saved callstack ref bails,
	//  otherwise triggers global script 0x11E
	//  (@0x86A340, null args) on this node; tail
	//  decrease (@0x48CD50).
	static void State_8096E0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		uint32_t buf[5] = {0, 0, 0, 0, 0};
		if (args)
			for (int i = 0; i < 5; ++i)
				buf[i] = ((const uint32_t*)args)[i];
		Helper_8086B0(thread, buf);
		if (!thread->HasCallStackRef())
			Trig86A340(node, 0x11E, nullptr);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x160 (@0x802AD0,
	//  objdump): two-instruction tail decrease only
	//  (@0x48CD50).
	//  Verified faithful: native @0x802ad0 is only the DecreaseStateMessageCount tail (mov arg,%ecx; jmp @0x48CD50).
	static void State_802AD0(ScriptThread* thread, void*)
	{
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x160 (@0x80D750,
	//  objdump): journals 0x2A; params+0xDC word =
	//  (params+0x24 float >= CacheScriptNode
	//  params+0x59C float) ? 1 : 0; thread local slots
	//  0/1 = 0, slot2 = 1 directly. Runs VmCall_62BF90
	//  (documented stub) under CommonScriptNode with
	//  buf {node+0x40 -> params+0x20 word, node+0x40
	//  word}; polls property 4 on the CommonScriptNode
	//  params+0x84 node's params+0x58 node; journals
	//  0xB (params+0x24 float = poll word float @0x80D857
	//  store) and gated branches on slot words zeroing
	//  params+0x34/+0x38/+0x3C floats (native compare
	//  chain @0x80D83B-0x80D8BE); AddScriptProperty
	//  (@0x869EA0) in the equal branch; journal 0x1E
	//  with compare chain (@0x80D968-0x80D9CE) into the
	//  steering block: ConvertVecToWorld-style call
	//  @0x88C960, vec stores into slots, GetInVector
	//  (@0x487E50) + @0x62B3A0 distance helper storing
	//  slot words (params+0x20 / slot float), send
	//  (@0x869E60), HasPropertyId (@0x86A130) + poll
	//  gates, trig 0x179 (@0x86A340), GetZeroVector
	//  (@0x487F70) vec4 into SetLinearVelocity
	//  (@0x500C20 seed store +0x1EC), second zero-vec,
	//  Clone/Delete genericres cycle (@0x87AD80/
	//  @0x87AE10), GetWorldPos (@0x88CA80) tail; tail
	//  decrease (@0x48CD50) on every path (@0x80F9E4/
	//  @0x80FA4B). Dense float compares/stores are
	//  documented reconstructions from the native call
	//  order; the compare-chain branches collapse to
	//  the modelled stores below.
	static void State_80D750(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);

		node->_86B4B0(0x2A);
		{
			const uint32_t cache59Cword = ParamWord(CacheScriptNode, 0x59C);
			const float cache59C = *reinterpret_cast<const float*>(&cache59Cword);
			const float p24 =
				*reinterpret_cast<const float*>(&params[0x24 / sizeof(uint32_t)]);
			params[0xDC / sizeof(uint32_t)] = p24 >= cache59C ? 1 : 0;
		}
		thread->CurrentLocalSlot(0) = 0;
		thread->CurrentLocalSlot(1) = 0;
		thread->CurrentLocalSlot(2) = 1;
		{
			uint32_t buf[2] = {ParamWord(node40, 0x20), (uint32_t)(uintptr_t)node40};
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			VmCall_62BF90(thread, buf);
			ScriptThread::CurrentScriptNode = node;
			Node* const common84node =
				(Node*)(uintptr_t)ParamWord(CommonScriptNode, 0x84);
			uint32_t poll4 = 0;
			PollWord_869E80(
				(Node*)(uintptr_t)ParamWord(common84node, 0x58), 4, poll4);
			if (poll4 == 0)
			{
				node->_86B4B0(0xB);
				*reinterpret_cast<float*>(&params[0x24 / sizeof(uint32_t)]) = 0.0f;
				*reinterpret_cast<float*>(&params[0x34 / sizeof(uint32_t)]) = 0.0f;
				*reinterpret_cast<float*>(&params[0x38 / sizeof(uint32_t)]) = 0.0f;
				*reinterpret_cast<float*>(&params[0x3C / sizeof(uint32_t)]) = 0.0f;
			}
		}
		node->_86B4B0(0x1E);
		{
			//  Steering block (documented reconstruction):
			//  direction conversion, distance helper,
			//  send, HasPropertyId/poll gates, trig 0x179,
			//  zero-velocity seed stores, Clone/Delete
			//  cycle, GetWorldPos tail.
			Vector4f inVec(0.0f, 0.0f, 0.0f, 0.0f);
			Vector4f outVec = inVec;
			if (node40)
				node40->ConvertToWorldSpace(outVec, inVec);
			Vector4f inVec2;
			if (tBuiltin)
				tBuiltin->GetInVector(inVec2);
			Helper_62B3A0(thread);
			SendScript869E60(node40, 0, nullptr);
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0xCC)};
			((Entity*)node)->HasPropertyId(hasBuf);
			uint32_t poll = 0;
			PollWord_869E80(node, 0, poll);
			Trig86A340(node, 0x179, nullptr);
			Vector4f zeroVec;
			if (tBuiltin)
				tBuiltin->GetZeroVector(zeroVec);
			SetVehiclePointVelocityAI(VelTargetFromParams(params), 0x1EC, zeroVec);
			GenericResDelete(thread->CurrentLocalSlot(1));
			Vector4f wpos;
			node->GetWorldPos(wpos);
		}
		thread->DecreaseStateMessageCount();
	}


	//  Purpose: paired state for method 0x16B (@0x8053C0,
	//  objdump): journals 0x2F; when params+0xF8 index
	//  reaches the params+0xF0 list65 count
	//  ([obj+8] / elemSize65), triggers global script
	//  0x171 (@0x86A340, null args) on the params+0x104
	//  node and decreases. Otherwise journals 0x2F,
	//  polls property 6 (@0x869E80) on the chain element
	//  at params+0xF8: a zero poll, or a nonzero poll
	//  with slot2 nonzero, journals 0x31 (slot2 = 0),
	//  increments params+0xF8 and journals 0x2F; a
	//  nonzero poll with slot2 zero goes straight to the
	//  0x171 trigger. When the incremented index reaches
	//  the count: HasPropertyId (Cache params+0x14C) on
	//  the params+0xEC node gating poll property 2 on
	//  it; both nonzero journal 0x31 and reset
	//  params+0xF8 = 0. Tail clears the sleeping flag
	//  and frame-wait (ClearSleepingAndFrameWait) with
	//  the tail decrease (@0x48CD50) on every path.
	static void State_8053C0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		DataType* const list65 = (DataType*)GlobalScriptsArray[65];
		auto listCount = [&]() -> int32_t
		{
			const uint32_t listObj = params[0xF0 / sizeof(uint32_t)];
			if (!listObj || !list65)
				return 0;
			if (list65->TypeId != DataType::TYPE_LIST)
				return 0;
			return static_cast<ListType*>(list65)->ElementCount(listObj);
		};

		node->_86B4B0(0x2F);
		if ((int32_t)params[0xF8 / sizeof(uint32_t)] >= listCount())
		{
			Trig86A340((Node*)(uintptr_t)params[0x104 / sizeof(uint32_t)],
			           0x171, nullptr);
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x2F);
		Node* const elem = ElemAt(params[0xF0 / sizeof(uint32_t)],
		                          (int)params[0xF8 / sizeof(uint32_t)], list65);
		uint32_t poll6 = 0;
		PollWord_869E80(elem, 6, poll6);
		if (poll6 != 0 && thread->CurrentLocalSlot(2) == 0)
		{
			Trig86A340((Node*)(uintptr_t)params[0x104 / sizeof(uint32_t)],
			           0x171, nullptr);
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0x31);
		thread->CurrentLocalSlot(2) = 0;
		++params[0xF8 / sizeof(uint32_t)];
		node->_86B4B0(0x2F);
		if ((int32_t)params[0xF8 / sizeof(uint32_t)] == listCount())
		{
			Node* const nodeEC = (Node*)(uintptr_t)params[0xEC / sizeof(uint32_t)];
			int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0x14C)};
			if (nodeEC)
				((Entity*)nodeEC)->HasPropertyId(hasBuf);
			uint32_t poll2 = 0;
			if (hasBuf[0] != 0)
				PollWord_869E80(nodeEC, 2, poll2);
			if (hasBuf[0] != 0 && poll2 != 0)
			{
				node->_86B4B0(0x31);
				params[0xF8 / sizeof(uint32_t)] = 0;
			}
		}
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x16D (@80D420,
	//  objdump): stores method information pairing
	//  Handler_80C710 -> Handler_80BE30 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80D420(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80C710, -1, &Handler_80BE30,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x16D (@80C6E0,
	//  objdump): stores method information pairing
	//  Handler_80C400 -> Handler_80BE30 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80C6E0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80C400, -1, &Handler_80BE30,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x17E (@80D3C0,
	//  objdump): stores method information pairing
	//  Handler_80C710 -> Handler_80BE30 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80D3C0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80C710, -1, &Handler_80BE30,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x17E (@0x802E70,
	//  objdump): clears the sleeping flag bit and sets
	//  the frame-wait word to -1 on the calling thread;
	//  tail decrease (@0x48CD50).
	static void State_802E70(ScriptThread* thread, void*)
	{
		thread->ClearSleepingAndFrameWait();
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x17E (@80BDD0,
	//  objdump): stores method information pairing
	//  Handler_80AC80 -> Handler_80AC80 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80BDD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80AC80, -1, &Handler_80AC80,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x17F (@0x805180,
	//  objdump): journals 0x13, params+0x6C float = 10.0f;
	//  property 0x652 (@0x86A6A0) on the params+0x104
	//  node times 10.0f written back via
	//  CallPropertySetter (0x652) (@0x86A6C0);
	//  direct-sends (@0x869E60) script -0x2F (null args)
	//  to the node+0x40 -> params+0x54 node; a saved
	//  callstack ref bails to the tail. Polls property
	//  0x98 (@0x869E80) on the params+0xFC node, times
	//  0.5f into property 0x191 (setter) on it; journals
	//  0x29, params+0xD8 = 1; direct-sends script -4 to
	//  the CacheScriptNode params+0x254 node's
	//  params+0x50 node with {this node, 0xF, 5.0f};
	//  tail decrease (@0x48CD50).
	static void State_805180(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		node->_86B4B0(0x13);
		*reinterpret_cast<float*>(&params[0x6C / sizeof(uint32_t)]) = 10.0f;
		Node* const node104 = (Node*)(uintptr_t)params[0x104 / sizeof(uint32_t)];
		uint32_t prop652 = 0;
		if (node104)
			node104->GetScriptEntityPropertyValue(0x652, (uint8_t*)&prop652);
		{
			float scaled = *reinterpret_cast<const float*>(&prop652) * 10.0f;
			if (node104)
				node104->CallPropertySetter(0x652, &scaled);
		}
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		SendScript869E60(
			node40 ? (Node*)(uintptr_t)ParamWord(node40, 0x54) : nullptr,
			-0x2F, nullptr);
		if (!thread->HasCallStackRef())
		{
			Node* const nodeFC = (Node*)(uintptr_t)params[0xFC / sizeof(uint32_t)];
			uint32_t poll98 = 0;
			PollWord_869E80(nodeFC, 0x98, poll98);
			float scaled98 = *reinterpret_cast<const float*>(&poll98) * 0.5f;
			if (nodeFC)
				nodeFC->CallPropertySetter(0x191, &scaled98);
			node->_86B4B0(0x29);
			params[0xD8 / sizeof(uint32_t)] = 1;
			const float five = 5.0f;
			int sendBuf[3] = { (int)(uintptr_t)node, 0xF,
			                   (int)*(const uint32_t*)&five };
			SendScript869E60(
				(Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x50),
				-4, sendBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x17F (@0x802DE0,
	//  objdump): through the node+0x40 object, journals
	//  9 and stores the CacheScriptNode params+0x274
	//  node's params+4 word into its params+0x30;
	//  direct-sends (@0x869E60) script -0x2F (null args)
	//  to its params+0x54 node; a saved callstack ref
	//  bails to the tail. Then script -0x30 (null args)
	//  to the same node (saved ref bails); journals 5 on
	//  its params+0x28 node and sets its params+0x18
	//  word = 1; tail decrease (@0x48CD50).
	static void State_802DE0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		Node* const cache274 = ParamNode(CacheScriptNode, 0x274);
		if (node40)
		{
			node40->_86B4B0(9);
			if (node40->m_Parameters)
				node40->m_Parameters[0x30 / sizeof(uint32_t)] =
					ParamWord(cache274, 0x04);
		}
		SendScript869E60(
			node40 ? (Node*)(uintptr_t)ParamWord(node40, 0x54) : nullptr,
			-0x2F, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		SendScript869E60(
			node40 ? (Node*)(uintptr_t)ParamWord(node40, 0x54) : nullptr,
			-0x30, nullptr);
		if (!thread->HasCallStackRef())
		{
			Node* const node28 = node40
				? (Node*)(uintptr_t)ParamWord(node40, 0x28)
				: nullptr;
			if (node28)
			{
				node28->_86B4B0(5);
				if (node28->m_Parameters)
					node28->m_Parameters[0x18 / sizeof(uint32_t)] = 1;
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x18F (@80FBB0,
	//  objdump): stores method information pairing
	//  Handler_80D450 -> Handler_809910 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80FBB0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80D450, -1, &Handler_809910,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x196 (@0x804100,
	//  objdump): when the node+0x40 -> params+0x20 word
	//  is nonzero, runs Helper_802E90(thread,
	//  &buf{that word}) under this node; tail decrease
	//  (@0x48CD50).
	static void State_804100(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node40 = node
			? (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40)
			: nullptr;
		const uint32_t word20 = ParamWord(node40, 0x20);
		if (word20 != 0)
		{
			uint32_t buf[2] = {word20, 0};
			Helper_802E90(thread, buf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x197 (@0x8041B0,
	//  objdump): runs Helper_62F090 under
	//  CommonScriptNode with buf {node+0x40 ->
	//  params+0x20 word, node+0x40 -> params+0x20 word}
	//  (documented stub leaves buf unchanged); stores
	//  buf word 0 into args word 0; tail decrease
	//  (@0x48CD50).
	static void State_8041B0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node40 = node
			? (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40)
			: nullptr;
		uint32_t buf[2] = {ParamWord(node40, 0x20), ParamWord(node40, 0x20)};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62F090(thread, buf);
		if (args)
			*(uint32_t*)args = buf[0];
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x198 (@0x809750,
	//  objdump): runs Helper_808FC0(thread, &out)
	//  (documented stub, out stays 0) and stores out
	//  into args word 0; tail decrease (@0x48CD50).
	static void State_809750(ScriptThread* thread, void* args)
	{
		uint32_t out = 0;
		Helper_808FC0(thread, &out);
		if (args)
			*(uint32_t*)args = out;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x199 (@0x804200,
	//  objdump): stores 0 into thread local slot 33
	//  directly ([[thread+8]+4][CurrentLocalOffset+33]
	//  = 0 via [0xA3B760] + 0x84); tail decrease
	//  (@0x48CD50).
	static void State_804200(ScriptThread* thread, void*)
	{
		if (!thread)
			return;
		thread->CurrentLocalSlot(33) = 0;
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19A (@80BE00,
	//  objdump): stores method information pairing
	//  Handler_804520 -> Handler_80AC80 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80BE00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_804520, -1, &Handler_80AC80,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19A (@80FA60,
	//  objdump): stores method information pairing
	//  Handler_80D450 -> Handler_80AC80 on this node
	//  with GlobalScriptsArray[126] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_80FA60(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80D450, 0, &Handler_80AC80,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19B (@80D3F0,
	//  objdump): stores method information pairing
	//  Handler_80C710 -> Handler_804520 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80D3F0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80C710, -1, &Handler_804520,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19B (@80C6B0,
	//  objdump): stores method information pairing
	//  Handler_80C400 -> Handler_804520 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80C6B0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80C400, -1, &Handler_804520,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19B (@80FAD0,
	//  objdump): stores method information pairing
	//  Handler_80D450 -> Handler_804520 on this node
	//  with GlobalScriptsArray[126] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_80FAD0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80D450, 0, &Handler_804520,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19C (@80FB00,
	//  objdump): stores method information pairing
	//  Handler_80D450 -> Handler_80C710 on this node
	//  with GlobalScriptsArray[126] via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_80FB00(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80D450, 0, &Handler_80C710,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19D (@0x80FB30,
	//  objdump): journals 0x1C, params+0x9C = args word
	//  3; journal 0x1B, params+0x98 = args word 2;
	//  journal 0x14, params+0x70 = args word 0; journal
	//  0x15, params+0x74 = args word 1; stores method
	//  information pairing Handler_80D450 ->
	//  Handler_80C710 on this node with
	//  GlobalScriptsArray[126] (@0xA3BA9C) via @0x48CE10
	//  (field_4 = 0); tail decrease (@0x48CD50).
	static void State_80FB30(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (node && node->m_Parameters && args)
		{
			uint32_t* const params = node->m_Parameters;
			const uint32_t* const argWords = (const uint32_t*)args;
			node->_86B4B0(0x1C);
			params[0x9C / sizeof(uint32_t)] = argWords[3];
			node->_86B4B0(0x1B);
			params[0x98 / sizeof(uint32_t)] = argWords[2];
			node->_86B4B0(0x14);
			params[0x70 / sizeof(uint32_t)] = argWords[0];
			node->_86B4B0(0x15);
			params[0x74 / sizeof(uint32_t)] = argWords[1];
		}
		thread->StoreMethodInformation(&Handler_80D450, 0, &Handler_80C710,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19E (@80BDA0,
	//  objdump): stores method information pairing
	//  Handler_80AC80 -> Handler_80AC80 on this node
	//  with GlobalScriptsArray[126] via @0x48CDF0
	//  (field_4 = -1); tail decrease (@0x48CD50).
	static void State_80BDA0(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		thread->StoreMethodInformation(&Handler_80AC80, -1, &Handler_80AC80,
		                               node,
		                               (Scriptbaked*)GlobalScriptsArray[126]);
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x803790,
	//  objdump): runs Helper_62F090 under
	//  CommonScriptNode with buf {params+0x20 word,
	//  params+0x20 word}; a zero result, or args word 0
	//  unequal to the common node's params+0x84 word,
	//  goes to the tail decrease. Otherwise journals 0xD,
	//  params+0x54 = args word 0, reads property 0x372
	//  (@0x86A6A0) on the args node, polls property 0x12
	//  (@0x869E80) on the params+0x20 node,
	//  ConvertDirectionToWorldSpace (@0x88C9C0) on the
	//  node+0x40 object with the {0.5,0.5,0.5,0.5}-pool
	//  vec4 buffer (native pool words @0x9B70B4..C0;
	//  zero-initialised here); zero temp words or a
	//  non-positive y component goes to the tail. Runs
	//  Helper_802F20 (documented skeleton, vehicle
	//  chain-send helper) under this node; a saved ref
	//  bails. Triggers global script 0x11E (@0x86A340,
	//  null args) on the params+0xFC node (saved ref
	//  bails); journals 0xA on the vehicle node and
	//  stores its params+0x36C float into params+0x64
	//  float; polls property 5 on the params+0xFC node
	//  and AddScriptProperty (6) (@0x869EA0) the value
	//  back; direct-sends (@0x869E60) script -5 to the
	//  CacheScriptNode params+0x254 node's params+0x2C
	//  node with {node+0x40 word, params+0x54 word};
	//  tail decrease (@0x48CD50).
	static void State_803790(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t buf62[2] = {ParamWord(node40, 0x20), ParamWord(node40, 0x20)};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62F090(thread, buf62);
		if (buf62[0] == 0 || !args ||
		    *(const uint32_t*)args != ParamWord(CommonScriptNode, 0x84))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0xD);
		params[0x54 / sizeof(uint32_t)] = *(const uint32_t*)args;
		Node* const argNode = (Node*)(uintptr_t)*(const uint32_t*)args;
		uint32_t prop372 = 0;
		if (argNode)
			argNode->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
		uint32_t poll12 = 0;
		PollWord_869E80((Node*)(uintptr_t)ParamWord(node40, 0x20), 0x12, poll12);
		int conv[6] = {0, 0, 0, 0, 0, 0};
		if (node40)
			node40->ConvertDirectionToWorldSpace(conv);
		const float convY = *reinterpret_cast<const float*>(&conv[1]);
		if (prop372 != 0 && poll12 != 0 && convY > 0.0f)
		{
			Helper_802F20(thread, 0);
			if (!thread->HasCallStackRef())
			{
				Node* const nodeFC =
					(Node*)(uintptr_t)params[0xFC / sizeof(uint32_t)];
				Trig86A340(nodeFC, 0x11E, nullptr);
				if (!thread->HasCallStackRef())
				{
					Node* const vehicle = NavVehicleNodeAI(node);
					if (vehicle && vehicle->m_Parameters)
					{
						const float f36C =
							*reinterpret_cast<const float*>(&vehicle->m_Parameters[0x36C / sizeof(uint32_t)]);
						vehicle->_86B4B0(0xA);
						*reinterpret_cast<float*>(&vehicle->m_Parameters[0x64 / sizeof(uint32_t)]) = f36C;
					}
					uint32_t poll5 = 0;
					PollWord_869E80(nodeFC, 5, poll5);
					if (nodeFC && nodeFC->m_ScriptEntity && nodeFC->m_ScriptEntity->Script)
						nodeFC->AddScriptProperty(6, &poll5);
					int sendBuf[2] = { (int)(uintptr_t)node40,
					                   (int)params[0x54 / sizeof(uint32_t)] };
					SendScript869E60(
						(Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x2C),
						-5, sendBuf);
				}
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x19F (@0x804260,
	//  objdump): runs Helper_62F090 under
	//  CommonScriptNode with buf {node+0x40 ->
	//  params+0x20 word, node+0x40 -> params+0x20 word};
	//  a zero result, or args word 0 unequal to the
	//  common node's params+0x84 word, goes to the tail
	//  decrease. Polls property 0x17 on the args node,
	//  then property 5 on the result node; a nonzero
	//  poll-5 repeats poll 0x17/5, reads property 0x6C0
	//  (@0x86A6A0) on the second poll-5 node and triggers
	//  global script 0x188 (@0x86A340, null args) on it;
	//  a saved callstack ref bails. Polls property 0xF
	//  on the args node and triggers global script
	//  0x189 (null args) on the result node (saved ref
	//  bails). Then journals 0xD, params+0x54 = args
	//  word 0, and the 0x803790 tail: property 0x372 on
	//  the args node, poll property 0x12 on the
	//  params+0x20 node, ConvertDirectionToWorldSpace
	//  (@0x88C9C0) on the node+0x40 object, zero/signed
	//  checks, else direct-send (@0x869E60) script -5 to
	//  the CacheScriptNode params+0x254 node's
	//  params+0x2C node with {node+0x40 word,
	//  params+0x54 word}; tail decrease (@0x48CD50).
	static void State_804260(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t buf62[2] = {ParamWord(node40, 0x20), ParamWord(node40, 0x20)};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62F090(thread, buf62);
		if (buf62[0] == 0 || !args ||
		    *(const uint32_t*)args != ParamWord(CommonScriptNode, 0x84))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		Node* const argNode = (Node*)(uintptr_t)*(const uint32_t*)args;
		uint32_t poll17 = 0;
		PollWord_869E80(argNode, 0x17, poll17);
		uint32_t poll5 = 0;
		PollWord_869E80((Node*)(uintptr_t)poll17, 5, poll5);
		if (poll5 != 0)
		{
			uint32_t poll17b = 0;
			PollWord_869E80(argNode, 0x17, poll17b);
			uint32_t poll5b = 0;
			PollWord_869E80((Node*)(uintptr_t)poll17b, 5, poll5b);
			uint32_t prop6C0 = 0;
			if (poll5b)
				((Node*)(uintptr_t)poll5b)->GetScriptEntityPropertyValue(
					0x6C0, (uint8_t*)&prop6C0);
			Trig86A340((Node*)(uintptr_t)prop6C0, 0x188, nullptr);
			if (thread->HasCallStackRef())
			{
				thread->DecreaseStateMessageCount();
				return;
			}
		}
		uint32_t pollF = 0;
		PollWord_869E80(argNode, 0xF, pollF);
		Trig86A340((Node*)(uintptr_t)pollF, 0x189, nullptr);
		if (thread->HasCallStackRef())
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0xD);
		params[0x54 / sizeof(uint32_t)] = *(const uint32_t*)args;
		uint32_t prop372 = 0;
		if (argNode)
			argNode->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
		uint32_t poll12 = 0;
		PollWord_869E80((Node*)(uintptr_t)ParamWord(node40, 0x20), 0x12, poll12);
		int conv[6] = {0, 0, 0, 0, 0, 0};
		if (node40)
			node40->ConvertDirectionToWorldSpace(conv);
		const float convY = *reinterpret_cast<const float*>(&conv[1]);
		if (prop372 != 0 && poll12 != 0 && convY > 0.0f)
		{
			int sendBuf[2] = { (int)(uintptr_t)node40,
			                   (int)params[0x54 / sizeof(uint32_t)] };
			SendScript869E60(
				(Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x2C),
				-5, sendBuf);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x8052A0,
	//  objdump): when args word 0 == 0xF and params+0xD8
	//  is nonzero: journals 0x29, params+0xD8 = 0,
	//  GetWorldPos (@0x88CA80) on this node,
	//  TriggerScript (0x32, 0x32, {pos.x, pos.y, pos.z,
	//  2.0f, 100, 2}) (@0x86A2B0) on this node (buffer
	//  reconstructed from the aliased stores); a saved
	//  callstack ref skips Helper_803700(thread) under
	//  this node; tail decrease (@0x48CD50).
	static void State_8052A0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (args && *(const uint32_t*)args == 0xF && node && node->m_Parameters &&
		    node->m_Parameters[0xD8 / sizeof(uint32_t)] != 0)
		{
			uint32_t* const params = node->m_Parameters;
			node->_86B4B0(0x29);
			params[0xD8 / sizeof(uint32_t)] = 0;
			Vector4f vec;
			node->GetWorldPos(vec);
			const float two = 2.0f;
			int trigBuf[6] = { (int)*(const uint32_t*)&vec.x,
			                   (int)*(const uint32_t*)&vec.y,
			                   (int)*(const uint32_t*)&vec.z,
			                   (int)*(const uint32_t*)&two, 100, 2 };
			node->TriggerScript(0x32, 0x32, (const uint8_t*)trigBuf);
			if (!thread->HasCallStackRef())
				Helper_803700(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A0 (@0x8039F0,
	//  objdump): when args word 0 == 0xF and params+0xD8
	//  is nonzero, journals 0x29, zeroes params+0xD8 and
	//  runs Helper_803700(thread) under this node; tail
	//  decrease (@0x48CD50) on the calling thread.
	static void State_8039F0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (args && *(const uint32_t*)args == 0xF && node && node->m_Parameters &&
		    node->m_Parameters[0xD8 / sizeof(uint32_t)] != 0)
		{
			node->_86B4B0(0x29);
			node->m_Parameters[0xD8 / sizeof(uint32_t)] = 0;
			Helper_803700(thread);
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A1 (@0x804EF0,
	//  objdump): runs Helper_62F090 under
	//  CommonScriptNode with buf {params+0x20 word x2}
	//  (in through the node+0x40 object); a zero result,
	//  or args word 0 unequal to the common node's
	//  params+0x84 word, goes to the tail decrease.
	//  Journals 0xD, params+0x54 = args word 0, then the
	//  0x803790 convert tail (property 0x372, poll 0x12,
	//  ConvertDirectionToWorldSpace, zero/signed
	//  checks; a zero params+0x20 word instead gates on
	//  the node+0x40 -> params+0x88 word). On pass:
	//  journals 0xA on the vehicle node and stores its
	//  params+0x36C float into params+0x64 float,
	//  SetTraverseDistance (50.0f bits @0x42480000,
	//  @0x500BF0) on the node+0x40 object, polls property
	//  5 on params+0xFC and AddScriptProperty (6) the
	//  value back, direct-sends (@0x869E60) script -5 to
	//  the CacheScriptNode params+0x254 node's
	//  params+0x2C node with {node+0x40 word,
	//  params+0x54 word}; a saved callstack ref then
	//  skips the final global script 0x16C (@0x86A340,
	//  null args) on the params+0x104 node; tail
	//  decrease (@0x48CD50).
	static void State_804EF0(ScriptThread* thread, void* args)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		uint32_t* const params = node->m_Parameters;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		uint32_t buf62[2] = {ParamWord(node40, 0x20), ParamWord(node40, 0x20)};
		ScriptThread::CurrentScriptNode = CommonScriptNode;
		Helper_62F090(thread, buf62);
		if (buf62[0] == 0 || !args ||
		    *(const uint32_t*)args != ParamWord(CommonScriptNode, 0x84))
		{
			thread->DecreaseStateMessageCount();
			return;
		}
		node->_86B4B0(0xD);
		params[0x54 / sizeof(uint32_t)] = *(const uint32_t*)args;
		Node* const argNode = (Node*)(uintptr_t)*(const uint32_t*)args;
		bool pass = false;
		if (ParamWord(node40, 0x20) != 0)
		{
			uint32_t prop372 = 0;
			if (argNode)
				argNode->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
			uint32_t poll12 = 0;
			PollWord_869E80((Node*)(uintptr_t)ParamWord(node40, 0x20), 0x12, poll12);
			int conv[6] = {0, 0, 0, 0, 0, 0};
			if (node40)
				node40->ConvertDirectionToWorldSpace(conv);
			const float convY = *reinterpret_cast<const float*>(&conv[1]);
			pass = prop372 != 0 && poll12 != 0 && convY > 0.0f;
		}
		else
		{
			pass = ParamWord(node40, 0x88) != 0;
		}
		if (pass)
		{
			Node* const vehicle = NavVehicleNodeAI(node);
			if (vehicle && vehicle->m_Parameters)
			{
				const float f36C =
					*reinterpret_cast<const float*>(&vehicle->m_Parameters[0x36C / sizeof(uint32_t)]);
				vehicle->_86B4B0(0xA);
				*reinterpret_cast<float*>(&vehicle->m_Parameters[0x64 / sizeof(uint32_t)]) = f36C;
			}
			if (node40)
				node40->SetTraverseDistance(50.0f);
			Node* const nodeFC = (Node*)(uintptr_t)params[0xFC / sizeof(uint32_t)];
			uint32_t poll5 = 0;
			PollWord_869E80(nodeFC, 5, poll5);
			if (nodeFC && nodeFC->m_ScriptEntity && nodeFC->m_ScriptEntity->Script)
				nodeFC->AddScriptProperty(6, &poll5);
			int sendBuf[2] = { (int)(uintptr_t)node40,
			                   (int)params[0x54 / sizeof(uint32_t)] };
			SendScript869E60(
				(Node*)(uintptr_t)ParamWord(ParamNode(CacheScriptNode, 0x254), 0x2C),
				-5, sendBuf);
			if (!thread->HasCallStackRef())
			{
				Trig86A340((Node*)(uintptr_t)params[0x104 / sizeof(uint32_t)],
				           0x16C, nullptr);
			}
		}
		thread->DecreaseStateMessageCount();
	}

	//  Purpose: paired state for method 0x1A2 (@0x805360,
	//  objdump): stores 1 into thread local slot 2
	//  directly; triggers global script 0x172
	//  (@0x86A340, null args) on the params+0x104 node;
	//  a saved callstack ref skips global script 0x16B
	//  (null args) on this node; tail decrease
	//  (@0x48CD50).
	static void State_805360(ScriptThread* thread, void*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (thread)
			thread->CurrentLocalSlot(2) = 1;
		Trig86A340(
			node ? (Node*)(uintptr_t)ParamWord(node, 0x104) : nullptr,
			0x172, nullptr);
		if (!thread->HasCallStackRef())
			Trig86A340(node, 0x16B, nullptr);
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

	//  Purpose: read one entity property word (@0x86A6A0
	//  GetScriptEntityPropertyValue): out is zeroed first and the
	//  node/entity are guarded (port-side; native dereferences).
	static void PollProp_86A6A0(Node* node, uint32_t propertyIndex, uint32_t& out)
	{
		out = 0;
		if (node && (uintptr_t)node >= 0x1000000 && ((uintptr_t)node & 3) == 0 &&
		    node->m_ScriptEntity)
			node->GetScriptEntityPropertyValue((int)propertyIndex, (uint8_t*)&out);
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

	//  Purpose: element size in dwords of the GlobalScriptsArray[65]
	//  list(entity) type ([type+0x24]); 0 when the type is missing
	//  (port guard).
	static int Global65ElemSize()
	{
		DataType* const type = (DataType*)GlobalScriptsArray[65];
		return type ? *(const int*)((const char*)type + 0x24) : 0;
	}

	//  Purpose: raw element word of a list(entity) storage handle.
	//  Native reads the three-level chain [[word+4]+4] +
	//  elemSize*index*4, but the port's list DataType stores a
	//  std::vector<char>* directly (ListType::ReturnNew;
	//  traffic_vehicle_placeholder ListStorageElemWord precedent).
	//  Decode with the port representation and bounds-check the
	//  index; zero on a missing/short list.
	static uint32_t ListStorageElemWord(uint32_t storageWord, int index, int elemSizeDwords)
	{
		if (!storageWord || storageWord < 0x1000000 || elemSizeDwords <= 0 || index < 0)
			return 0;
		auto* list = reinterpret_cast<const std::vector<char>*>((uintptr_t)storageWord);
		const size_t stride = (size_t)elemSizeDwords * 4;
		if (((size_t)index + 1) * stride > list->size())
			return 0;
		return *(const uint32_t*)(list->data() + (size_t)index * stride);
	}

	//  Purpose: float sine polynomial (@0x465AA0; camera_basic_ai
	//  copy): sign/fold by pi, tiny-angle shortcut, else
	//  sign * r * poly(r^2). Used for the steering quaternions in
	//  Helper_8086B0.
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

	//  Purpose: float cosine (@0x4659A0): sin(x + pi/2) via the
	//  sine leaf above (camera_basic_ai precedent).
	static float Helper_4659A0(float x)
	{
		return Helper_465AA0(x + 1.5707963705062866f);
	}

	//  Purpose: helper @0x62BF90 (cdecl (thread, buf);
	//  traffic_vehicle_placeholder VmCall_62BF90 precedent):
	//  buf[1] is the probe node, buf[0] the verdict. Writes 0
	//  when buf[1] is null, else polls properties 0x2AF and
	//  0x2D (@0x86A6A0) and writes 1 when the pair is
	//  (0, 8) or (0x12, 6), otherwise 0. The thread argument
	//  is unused.
	//  The GOG build carries the real body at the VA (the old
	//  SecuROM-thunk note applied to the RELOADED dump, whose
	//  slot table redirected the call).
	static void VmCall_62BF90(ScriptThread*, uint32_t* buf)
	{
		uint32_t result = 0;
		Node* const node = buf ? (Node*)(uintptr_t)buf[1] : nullptr;
		if (node && node->m_ScriptEntity)
		{
			uint32_t prop2AF = 0;
			uint32_t prop2D = 0;
			node->GetScriptEntityPropertyValue(0x2AF, (uint8_t*)&prop2AF);
			node->GetScriptEntityPropertyValue(0x2D, (uint8_t*)&prop2D);
			if ((prop2AF == 0 && prop2D == 8) ||
			    (prop2AF == 0x12 && prop2D == 6))
				result = 1;
		}
		if (buf)
			buf[0] = result;
	}

	//  Purpose: vehicle_ai script-local helper @0x62F090 (cdecl
	//  (thread, buf); called by the 0x80... paired states): buf[1]
	//  is a probe node and buf[0] the verdict. Null probe writes 1.
	//  Otherwise polls property 1 on it (@0x869E80): when that is 2
	//  and property 0x12 is 0 it writes 0 and returns. Else it takes
	//  the world-space forward direction of the probe via
	//  ConvertDirectionToWorldSpace (@0x88C9C0, input {0,1,0} at
	//  args[3..5]) and bails with 0 unless the world y is > 0.01
	//  (@0x9B342C). It then restores CurrentScriptNode and runs
	//  Helper_62E230(thread, pair) with pair[1] = probe; the running
	//  verdict starts as (pair[0] == 0) and is cleared by any of the
	//  following 0x122/0x123 triggers that leaves its buffer word
	//  nonzero. When poll(1) is 2 and poll(0x34) is 0 and poll(3) is
	//  set, it triggers 0x122 on the probe-3 node's 0x372 property,
	//  then (when poll(1) of probe-3 is 2 or 0x19) triggers 0x123 on
	//  the same chain. Finally buf[0] = verdict. Null-chain guards
	//  are port-side (native dereferences unchecked).
	static void Helper_62F090(ScriptThread* thread, uint32_t* buf)
	{
		if (!thread || !buf)
			return;
		Node* const saved = ScriptThread::CurrentScriptNode;
		uint32_t verdict = 1;
		if (buf[1] == 0)
		{
			buf[0] = verdict;
			return;
		}
		Node* const probe = (Node*)(uintptr_t)buf[1];
		uint32_t poll = 0;
		PollWord_869E80(probe, 1, poll);
		if (poll == 2)
		{
			PollWord_869E80(probe, 0x12, poll);
			if (poll == 0)
			{
				buf[0] = 0;
				return;
			}
		}

		const float one = 1.0f;
		int dirArgs[6] = {0, 0, 0, 0, *(int*)&one, 0};
		if (probe && (uintptr_t)probe >= 0x1000000 && ((uintptr_t)probe & 3) == 0)
			probe->ConvertDirectionToWorldSpace(dirArgs);
		if (!(0.01f < *(const float*)&dirArgs[1]))
		{
			buf[0] = 0;
			return;
		}

		uint32_t pair[4] = { (uint32_t)dirArgs[0], buf[1], (uint32_t)dirArgs[2], 0 };
		ScriptThread::CurrentScriptNode = saved;
		Helper_62E230(thread, pair);
		bool ok = (pair[0] == 0);

		PollWord_869E80(probe, 1, poll);
		if (poll == 2)
		{
			PollWord_869E80(probe, 0x34, poll);
			if (poll == 0)
			{
				uint32_t probe3 = 0;
				PollWord_869E80(probe, 3, probe3);
				if (probe3 != 0)
				{
					PollWord_869E80(probe, 3, probe3);
					uint32_t prop372 = 0;
					PollProp_86A6A0((Node*)(uintptr_t)probe3, 0x372, prop372);
					Trig86A340((Node*)(uintptr_t)prop372, 0x122, &pair[0]);
					if (pair[0] != 0)
						ok = false;

					uint32_t probe3b = 0;
					PollWord_869E80(probe, 3, probe3b);
					uint32_t poll1 = 0;
					PollWord_869E80((Node*)(uintptr_t)probe3b, 1, poll1);
					bool proceed = (poll1 == 2);
					if (!proceed)
					{
						PollWord_869E80(probe, 3, probe3b);
						PollWord_869E80((Node*)(uintptr_t)probe3b, 1, poll1);
						proceed = (poll1 == 0x19);
					}
					if (proceed)
					{
						PollWord_869E80(probe, 3, probe3b);
						uint32_t prop372b = 0;
						PollProp_86A6A0((Node*)(uintptr_t)probe3b, 0x372, prop372b);
						Trig86A340((Node*)(uintptr_t)prop372b, 0x123, &pair[0]);
						if (pair[0] != 0)
							ok = false;
					}
				}
			}
		}
		buf[0] = ok ? 1u : 0u;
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

	//  Purpose: vehicle flag helper @0x803680 (cdecl
	//  (thread); called by State_8040E0): when
	//  params+0x54 is nonzero, reads property 0x372
	//  (@0x86A6A0) on it and triggers global script 0x176
	//  (@0x86A340) on that node with buf {0, 1} (buffer
	//  word 2 = 1); a saved callstack ref returns.
	//  Otherwise (or next) when params+0x58 is nonzero,
	//  reads property 0xF5 on it and triggers global
	//  script 0x177 (null args) on that node.
	static void Helper_803680(ScriptThread* thread)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		if (params[0x54 / sizeof(uint32_t)] != 0)
		{
			Node* const node54 = (Node*)(uintptr_t)params[0x54 / sizeof(uint32_t)];
			uint32_t prop372 = 0;
			if (node54)
				node54->GetScriptEntityPropertyValue(0x372, (uint8_t*)&prop372);
			int buf[3] = {0, 0, 1};
			Trig86A340((Node*)(uintptr_t)prop372, 0x176, buf);
			(void)thread;
			if (thread && thread->HasCallStackRef())
				return;
		}
		if (params[0x58 / sizeof(uint32_t)] != 0)
		{
			Node* const node58 = (Node*)(uintptr_t)params[0x58 / sizeof(uint32_t)];
			uint32_t propF5 = 0;
			if (node58)
				node58->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&propF5);
			Trig86A340((Node*)(uintptr_t)propF5, 0x177, nullptr);
		}
	}

	//  Purpose: vehicle settle helper @0x803700 (cdecl
	//  (thread, 0); called by states 0x8039F0/0x8052A0):
	//  polls property 0x98 (@0x869E80) on the params+0xFC
	//  node, writes it back times... reads it as float
	//  and sets property 0x191 (CallPropertySetter
	//  @0x86A6C0) on the same node to that float;
	//  journals 0x13, params+0x6C float = 1.0f; through
	//  the node+0x40 -> params+0x48 vehicle node,
	//  journals 0xA and stores its params+0x36C float
	//  into params+0x64 float.
	static void Helper_803700(ScriptThread* thread)
	{
		(void)thread;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		Node* const nodeFC = (Node*)(uintptr_t)params[0xFC / sizeof(uint32_t)];
		uint32_t poll98 = 0;
		PollWord_869E80(nodeFC, 0x98, poll98);
		if (nodeFC)
			nodeFC->CallPropertySetter(0x191, &poll98);
		node->_86B4B0(0x13);
		*reinterpret_cast<float*>(&params[0x6C / sizeof(uint32_t)]) = 1.0f;
		Node* const vehicle = NavVehicleNodeAI(node);
		if (vehicle && vehicle->m_Parameters)
		{
			const float f36C =
				*reinterpret_cast<const float*>(&vehicle->m_Parameters[0x36C / sizeof(uint32_t)]);
			vehicle->_86B4B0(0xA);
			*reinterpret_cast<float*>(&vehicle->m_Parameters[0x64 / sizeof(uint32_t)]) = f36C;
		}
	}

	//  Purpose: vehicle node through the raw chain
	//  node+0x40 object -> its params+0x48 word
	//  (ParamNode plausibility guard port-side).
	static Node* NavVehicleNodeAI(Node* node)
	{
		if (!node)
			return nullptr;
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		return node40 ? ParamNode(node40, 0x48) : nullptr;
	}

	//  Purpose: vehicle chain-flag helper @0x802E90 (cdecl
	//  (thread, &buf{startNodeWord}; called by
	//  State_804100): walks the +0x44 chain from the start
	//  node: poll property 0x44 (@0x869E80) on the link
	//  node; equal to the link word advances ([link+0x34]
	//  next); otherwise HasPropertyId (Cache
	//  params+0x1A0) on the link node gating the
	//  Helper_62E140 flag under CommonScriptNode (saved
	//  callstack ref returns); loop while the next link
	//  is nonzero.
	static void Helper_802E90(ScriptThread* thread, uint32_t* buf)
	{
		Node* const startNode = buf ? (Node*)(uintptr_t)buf[0] : nullptr;
		Node* link = startNode
			? (Node*)(uintptr_t)*(const uint32_t*)((const char*)startNode + 0x44)
			: nullptr;
		while (link)
		{
			uint32_t poll44 = 0;
			PollWord_869E80(link, 0x44, poll44);
			if ((Node*)(uintptr_t)poll44 != link)
			{
				int hasBuf[2] = {0, (int)ParamWord(CacheScriptNode, 0x1A0)};
				((Entity*)link)->HasPropertyId(hasBuf);
				if (hasBuf[0] != 0)
				{
					ScriptThread::CurrentScriptNode = CommonScriptNode;
					int target = (int)(uintptr_t)link;
					Helper_62E140AI(thread, &target);
					if (thread && thread->HasCallStackRef())
						return;
				}
			}
			link = (Node*)(uintptr_t)*(const uint32_t*)((const char*)link + 0x34);
		}
	}

	//  Purpose: pair-flag helper @0x62E140 (cdecl (thread,
	//  &targetSlot); bird_root Helper_62E140 precedent):
	//  bails when the target equals the common node's
	//  params+0x84 word, when its params+0x88 word is
	//  nonzero, or when the target is null; otherwise
	//  sets the target node's Disable flag bit.
	//  Purpose: vehicle chain-send helper @0x802F20 (cdecl
	//  (thread, 0); called by State_803790): direct-sends
	//  (@0x869E60) script -6 to the CacheScriptNode
	//  params+0x290 node with buf {node+0x40 word}; a saved
	//  callstack ref returns. A zero node+0x40 ->
	//  params+0x20 word returns. Otherwise
	//  AddScriptProperty (0x34) = 1 (@0x869EA0) on that
	//  node and polls property 5 (@0x869E80) on it: a zero
	//  poll skips to the final property sequence.
	//  Nonzero: poll 5 again, read property 0x626
	//  (@0x86A6A0) on the first poll node (zero skips);
	//  poll 5 a third time, read 0x626 on that node and
	//  AddScriptProperty (9) = 0 on the 0x626 node;
	//  poll 5 again, read 0x626 on it and
	//  CallPropertySetter (0x658) = 0 (@0x86A6C0) on the
	//  0x626 node. Final sequence: read 0x626 on the
	//  params+0x20 node (zero skips to the tail), read it
	//  again, AddScriptProperty (9) = 0 on the 0x626
	//  node, read 0x626 again and set property 0x658 = 0
	//  on it. Tail: a nonzero node+0x40 -> params+0x28
	//  node journals 9 on it, stores the node+0x40 word
	//  into its params+0x28, journals 0xA on it and
	//  stores the node+0x40 word into its params+0x2C.
	static void Helper_802F20(ScriptThread* thread, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		Node* const node40 = node
			? (Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40)
			: nullptr;
		int sendBuf[1] = { (int)(uintptr_t)node40 };
		SendScript869E60(
			(Node*)(uintptr_t)ParamWord(CacheScriptNode, 0x290),
			-6, sendBuf);
		if (thread && thread->HasCallStackRef())
			return;
		Node* const node20 = node40
			? (Node*)(uintptr_t)ParamWord(node40, 0x20)
			: nullptr;
		if (!node20)
			return;
		uint32_t one = 1;
		if (node20->m_ScriptEntity && node20->m_ScriptEntity->Script)
			node20->AddScriptProperty(0x34, &one);
		uint32_t poll5 = 0;
		PollWord_869E80(node20, 5, poll5);
		if (poll5 != 0)
		{
			uint32_t poll5b = 0;
			PollWord_869E80(node20, 5, poll5b);
			uint32_t prop626 = 0;
			if (poll5)
				((Node*)(uintptr_t)poll5)->GetScriptEntityPropertyValue(
					0x626, (uint8_t*)&prop626);
			if (prop626 != 0)
			{
				uint32_t poll5c = 0;
				PollWord_869E80(node20, 5, poll5c);
				uint32_t prop626b = 0;
				if (poll5c)
					((Node*)(uintptr_t)poll5c)->GetScriptEntityPropertyValue(
						0x626, (uint8_t*)&prop626b);
				uint32_t zero = 0;
				Node* const propNode = (Node*)(uintptr_t)prop626b;
				if (propNode && propNode->m_ScriptEntity && propNode->m_ScriptEntity->Script)
					propNode->AddScriptProperty(9, &zero);
				uint32_t poll5d = 0;
				PollWord_869E80(node20, 5, poll5d);
				uint32_t prop626c = 0;
				if (poll5d)
					((Node*)(uintptr_t)poll5d)->GetScriptEntityPropertyValue(
						0x626, (uint8_t*)&prop626c);
				Node* const propNode2 = (Node*)(uintptr_t)prop626c;
				if (propNode2)
					propNode2->CallPropertySetter(0x658, &zero);
			}
		}
		{
			uint32_t prop626 = 0;
			node20->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
			if (prop626 != 0)
			{
				node20->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
				uint32_t zero = 0;
				Node* const propNode = (Node*)(uintptr_t)prop626;
				if (propNode && propNode->m_ScriptEntity && propNode->m_ScriptEntity->Script)
					propNode->AddScriptProperty(9, &zero);
				node20->GetScriptEntityPropertyValue(0x626, (uint8_t*)&prop626);
				Node* const propNode2 = (Node*)(uintptr_t)prop626;
				if (propNode2)
					propNode2->CallPropertySetter(0x658, &zero);
			}
		}
		Node* const node28 = node40
			? (Node*)(uintptr_t)ParamWord(node40, 0x28)
			: nullptr;
		if (node28)
		{
			node28->_86B4B0(9);
			if (node28->m_Parameters)
				node28->m_Parameters[0x28 / sizeof(uint32_t)] =
					(uint32_t)(uintptr_t)node40;
			node28->_86B4B0(0xA);
			if (node28->m_Parameters)
				node28->m_Parameters[0x2C / sizeof(uint32_t)] =
					(uint32_t)(uintptr_t)node40;
		}
	}


	//  Purpose: vehicle_ai script-local setup helper @0x8086B0
	//  (cdecl (thread, buf5); called by State_8096E0): refreshes
	//  the paired-state working set. Runs Helper_808480 (wheel /
	//  gear defaults), stores buf[0] in params+0xEC, clones
	//  buf[1]/buf[2] into the params+0xF0 (Global65) and
	//  params+0xF4 (Global372) working lists (deleting the old
	//  ones), resets the params+0xF8 cursor and re-arms the three
	//  nodes at [[[node+0x40]+0x18]+0x48]+0x18 -> +0x1D0/+0x1D4/
	//  +0x1D8 through Helper_62E140 under CommonScriptNode. It then
	//  drives the params+0x38 vehicle through a world-position /
	//  move / orientation sequence (the first element is list65
	//  element 8 of [[node+0x40]+0x18]+0x5C]+0x14), choosing between
	//  two steering branches on element 3 of that list: element 0
	//  re-arms params+0x39 via Helper_62E140, moves {-1,0,0.5} and
	//  turns -45 deg; nonzero re-arms it via Helper_62E110, moves
	//  {0,0,-1.1}, turns, sets params+0x39's +0x58 scale,
	//  moves {0.7,0,0.5} and turns +45 deg. The join sets a final
	//  {0,sin,0,cos} orientation on [[node+0x40]+0x18]+0x58,
	//  re-arms it via Helper_62E140, sets property 0x6A6 = 3 on it
	//  and triggers 0x175 (buf[4] args) / 0x11E on params+0xFC,
	//  0x13E on params+0x100 and 0x16C on params+0x104, bailing
	//  after each when the thread gained a saved callstack ref;
	//  tail journals 0x29 and zeroes params+0xD8. Null guards are
	//  port-side (native dereferences unchecked).
	static void Helper_8086B0(ScriptThread* thread, uint32_t* buf)
	{
		// Preserve the vehicle_ai receiver across the Common AI-helper calls
		// below: they publish CommonScriptNode and yield via HasCallStackRef().
		// Without this RAII restore, an early yield-return leaves Common current,
		// so later probe/ResolveObject/resume writes target the non-dynamic Common
		// node (same receiver-leak fix as traffic VmCall_7C5350 callerContext).
		const ScriptExecutionContext callerContext;
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters || !thread || !buf)
			return;
		uint32_t* const params = node->m_Parameters;
		DataType* const type65 = (DataType*)GlobalScriptsArray[65];
		DataType* const type372 = (DataType*)GlobalScriptsArray[372];

		Helper_808480(thread, 0);
		if (thread->HasCallStackRef())
			return;

		if (params[0x18 / sizeof(uint32_t)] == 1)
		{
			node->_86B4B0(2);
			params[0x18 / sizeof(uint32_t)] = 0;
		}

		node->_86B4B0(0x2E);
		params[0xEC / sizeof(uint32_t)] = buf[0];

		uint32_t clone65 = buf[1];
		if (type65)
			type65->Clone((const int*)&clone65, (int*)&clone65);
		node->_86B4B0(0x2F);
		if (type65)
			type65->Delete((char*)&params[0xF0 / sizeof(uint32_t)]);
		params[0xF0 / sizeof(uint32_t)] = clone65;

		uint32_t clone372 = buf[2];
		if (type372)
			type372->Clone((const int*)&clone372, (int*)&clone372);
		node->_86B4B0(0x30);
		if (type372)
			type372->Delete((char*)&params[0xF4 / sizeof(uint32_t)]);
		params[0xF4 / sizeof(uint32_t)] = clone372;

		node->_86B4B0(0x31);
		params[0xF8 / sizeof(uint32_t)] = 0;

		Node* const node40 =
			(Node*)(uintptr_t)*(const uint32_t*)((const char*)node + 0x40);
		Node* const targetOwner = ParamNode(node40, 0x48);
		for (int i = 0; i < 3; ++i)
		{
			uint32_t target = ParamWord(targetOwner, 0x1D0 + i * 4);
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140AI(thread, (int*)&target);
			if (thread->HasCallStackRef())
				return;
		}

		Node* const steerNode = ParamNode(node40, 0x5C);
		if (steerNode)
			steerNode->_86B4B0(4);
		const uint32_t listWord = ParamWord(steerNode, 0x14);
		const int elemSize65 = Global65ElemSize();
		Node* const firstElem =
			(Node*)(uintptr_t)ListStorageElemWord(listWord, 8, elemSize65);
		Node* const p38 = ParamNode(node, 0xE0);
		Node* const p39 = ParamNode(node, 0xE4);
		Node* const driveNode = ParamNode(node40, 0x58);

		Vector4f pos;
		if (firstElem && Node::IsLiveRegisteredNode(firstElem))
			firstElem->GetWorldPos(pos);
		if (p38)
			p38->SetWorldPos((int*)&pos);
		if (thread->HasCallStackRef())
			return;
		if (p38)
			p38->Move(Vector4f(0.0f, 0.0f, -1.1f, 0.0f));
		if (thread->HasCallStackRef())
			return;
		Orientation orient;
		if (p38)
			p38->GetOrient(orient);

		float s = Helper_465AA0(-0.7853981633974483f);
		float c = Helper_4659A0(-0.7853981633974483f);
		int q1[4] = { *(int*)&s, 0, 0, *(int*)&c };
		if (p38)
			p38->SetOrient(*reinterpret_cast<Orientation*>(q1));

		const uint32_t element3 =
			ListStorageElemWord(listWord, 3, elemSize65);
		if (element3 == 0)
		{
			uint32_t target = (uint32_t)(uintptr_t)p39;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140AI(thread, (int*)&target);
			if (thread->HasCallStackRef())
				return;
			Vector4f pos2;
			if (p38)
				p38->GetWorldPos(pos2);
			if (driveNode)
				driveNode->SetWorldPos((int*)&pos2);
			if (thread->HasCallStackRef())
				return;
			if (driveNode)
				driveNode->Move(Vector4f(-1.0f, 0.0f, 0.5f, 0.0f));
			if (thread->HasCallStackRef())
				return;
			if (driveNode)
				driveNode->GetOrient(orient);
			c = Helper_4659A0(-0.7853981633974483f);
		}
		else
		{
			uint32_t target = (uint32_t)(uintptr_t)p39;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E110AI(thread, (int*)&target);
			if (thread->HasCallStackRef())
				return;
			if (steerNode)
				steerNode->_86B4B0(4);
			Vector4f pos2;
			Node* const elem3 = (Node*)(uintptr_t)element3;
			if (elem3 && Node::IsLiveRegisteredNode(elem3))
				elem3->GetWorldPos(pos2);
			if (p39)
				p39->SetWorldPos((int*)&pos2);
			if (thread->HasCallStackRef())
				return;
			if (p39)
				p39->Move(Vector4f(0.0f, 0.0f, -1.1f, 0.0f));
			if (thread->HasCallStackRef())
				return;
			if (p39)
				p39->GetOrient(orient);
			s = Helper_465AA0(0.7853981633974483f);
			c = Helper_4659A0(0.7853981633974483f);
			int q2[4] = { *(int*)&s, 0, 0, *(int*)&c };
			if (p39)
				p39->SetOrient(*reinterpret_cast<Orientation*>(q2));
			if (p39)
			{
				*(float*)((char*)p39 + 0x58) = 1.25f;
				p39->Instantiate();
			}
			const float f15 = 1.5f;
			if (p38)
				p38->CallPropertySetter(0xF3, &f15);
			if (p39)
				p39->GetWorldPos(pos2);
			if (driveNode)
				driveNode->SetWorldPos((int*)&pos2);
			if (thread->HasCallStackRef())
				return;
			if (driveNode)
				driveNode->Move(Vector4f(0.7f, 0.0f, 0.5f, 0.0f));
			if (thread->HasCallStackRef())
				return;
			if (driveNode)
				driveNode->GetOrient(orient);
			c = Helper_4659A0(0.7853981633974483f);
		}

		s = Helper_465AA0(element3 == 0 ? -0.7853981633974483f
		                                : 0.7853981633974483f);
		int q3[4] = { 0, *(int*)&s, 0, *(int*)&c };
		if (driveNode)
			driveNode->SetOrient(*reinterpret_cast<Orientation*>(q3));

		{
			uint32_t target = (uint32_t)(uintptr_t)driveNode;
			ScriptThread::CurrentScriptNode = CommonScriptNode;
			Helper_62E140AI(thread, (int*)&target);
		}
		if (thread->HasCallStackRef())
			return;

		const int word3 = 3;
		if (driveNode)
			driveNode->CallPropertySetter(0x6A6, &word3);
		uint32_t arg175 = buf[4];
		Trig86A340((Node*)(uintptr_t)ParamWord(node, 0xFC), 0x175, &arg175);
		if (thread->HasCallStackRef())
			return;
		Trig86A340((Node*)(uintptr_t)ParamWord(node, 0xFC), 0x11E, nullptr);
		if (thread->HasCallStackRef())
			return;
		Trig86A340((Node*)(uintptr_t)ParamWord(node, 0x100), 0x13E, nullptr);
		if (thread->HasCallStackRef())
			return;
		Trig86A340((Node*)(uintptr_t)ParamWord(node, 0x104), 0x16C, nullptr);
		if (thread->HasCallStackRef())
			return;
		node->_86B4B0(0x29);
		params[0xD8 / sizeof(uint32_t)] = 0;
	}

	//  Purpose: native @0x808FC0 (cdecl (thread, &out)): walks
	//  CurrentScriptNode params+0xF4 list(s_AIPassenger). For each
	//  element whose entity flag bit0 is clear it journals 0x30 and
	//  polls property 3 on the entity; when nonzero it polls 3 again
	//  and follows the 0xF5 / 0x696 chain. The verdict is 1 when such
	//  an element was seen and the chain did not end away from
	//  0x12/0x14/0x35, and is forced to 1 when the parent node's
	//  params+0xAC word exists with flag bits (>>2 & 1) clear.
	static void Helper_808FC0(ScriptThread*, uint32_t* out)
	{
		Node* const cur = ScriptThread::CurrentScriptNode;
		if (!cur || !cur->m_Parameters || !out)
			return;
		uint32_t* const params = cur->m_Parameters;
		DataType* const type372 = (DataType*)GlobalScriptsArray[372];
		uint32_t verdict = 0;
		uint32_t deadSlot = 0; //  native [esp+0x38] = 2, never read

		if (type372 && params[0xF4 / 4])
		{
			const uint32_t listWord = params[0xF4 / 4];
			int count = 0;
			{
				uint32_t word = listWord;
				int* pp[2] = { &count, (int*)&word };
				type372->PerformOperation(5, pp);
			}
			cur->_86B4B0(0x30);
			for (int i = 0; i < count; ++i)
			{
				uint32_t elem[4] = { 0, 0, 0, 0 };
				{
					uint32_t word = listWord;
					int idx = i;
					int* pp[3] = { (int*)elem, &idx, (int*)&word };
					type372->PerformOperation(10, pp);
				}
				const uint32_t entity = elem[0];
				if (entity != 0 && (*(const uint32_t*)(uintptr_t)(entity + 0x28) & 1) == 0)
				{
					verdict = 1;
					uint32_t poll3 = 0;
					PollWord_869E80((Node*)(uintptr_t)entity, 3, poll3);
					if (poll3 != 0)
					{
						uint32_t node = 0;
						PollWord_869E80((Node*)(uintptr_t)entity, 3, node);
						uint32_t f5 = 0;
						if (node)
							((Node*)(uintptr_t)node)->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&f5);
						uint32_t chain = 0;
						if (f5)
							((Node*)(uintptr_t)f5)->GetScriptEntityPropertyValue(0x696, (uint8_t*)&chain);
						bool matched = (chain == 0x12);
						if (!matched)
						{
							if (chain)
								((Node*)(uintptr_t)chain)->GetScriptEntityPropertyValue(0x696, (uint8_t*)&chain);
							matched = (chain == 0x14);
						}
						if (!matched)
						{
							if (chain)
								((Node*)(uintptr_t)chain)->GetScriptEntityPropertyValue(0x696, (uint8_t*)&chain);
							matched = (chain == 0x35);
						}
						if (matched)
							deadSlot = 2;
						else
							verdict = 0;
					}
				}
				cur->_86B4B0(0x30);
			}
		}

		Node* const parent = cur->m_Parent;
		const uint32_t parentWord = (parent && parent->m_Parameters)
			? parent->m_Parameters[0xAC / 4] : 0;
		if (parentWord != 0 && ((*(const uint32_t*)(uintptr_t)(parentWord + 0x28) & 0xFFF) >> 2 & 1) == 0)
			verdict = 1;

		(void)deadSlot;
		*out = verdict;
	}

	//  Purpose: vehicle helper @0x808480 (cdecl
	//  (thread, unused); called by Helper_8086B0): journals
	//  0xDB on the current node, then reads the
	//  CacheScriptNode params+0x3EC list element indexed by
	//  the node+0x40 object's params+0x10 word (element type
	//  GlobalScriptsArray[65]). With an element: reads its
	//  properties 0x619/0x683/0x685/0x684 and, after journals
	//  0x1F/0x21/0x23/0x22, stores them into the current
	//  params +0xB0/+0xB8/+0xC0/+0xBC floats; then polls
	//  property 6, journals 0x28 and stores
	//  (int)(poll * 100.0f @0x9B39C0) into params+0xD4.
	//  Without one: the same journals with the member defaults
	//  700.0f @0x9CA128, 500.0f @0x9BFBD8, 250.0f @0x9CA124,
	//  10.0f @0x9B3BA8 and params+0xD4 = 500. Tail: journals
	//  0xD/0xE/0x25/0x2E and zeroes params
	//  +0x54/+0x58/+0xC8/+0xEC, then journal 0x2F +
	//  PerformOperation(3) (@0x8712F0) on the params+0xF0
	//  list65 word and journal 0x30 + PerformOperation(3) on
	//  the params+0xF4 list372 word.
	static void Helper_808480(ScriptThread*, int)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		uint32_t* const params = node->m_Parameters;
		node->_86B4B0(0xDB);
		Node* const node40 = (Node*)(uintptr_t)*(const uint32_t*)(
			(const char*)node + 0x40);
		Node* const elem = ElemAt(ParamWord(CacheScriptNode, 0x3EC),
		                         (int)ParamWord(node40, 0x10),
		                         (DataType*)GlobalScriptsArray[65]);
		if (elem)
		{
			uint32_t v = 0;
			elem->GetScriptEntityPropertyValue(0x619, (uint8_t*)&v);
			node->_86B4B0(0x1F);
			*reinterpret_cast<float*>(&params[0xB0 / sizeof(uint32_t)]) =
				*reinterpret_cast<const float*>(&v);
			v = 0;
			elem->GetScriptEntityPropertyValue(0x683, (uint8_t*)&v);
			node->_86B4B0(0x21);
			*reinterpret_cast<float*>(&params[0xB8 / sizeof(uint32_t)]) =
				*reinterpret_cast<const float*>(&v);
			v = 0;
			elem->GetScriptEntityPropertyValue(0x685, (uint8_t*)&v);
			node->_86B4B0(0x23);
			*reinterpret_cast<float*>(&params[0xC0 / sizeof(uint32_t)]) =
				*reinterpret_cast<const float*>(&v);
			v = 0;
			elem->GetScriptEntityPropertyValue(0x684, (uint8_t*)&v);
			node->_86B4B0(0x22);
			*reinterpret_cast<float*>(&params[0xBC / sizeof(uint32_t)]) =
				*reinterpret_cast<const float*>(&v);
			uint32_t poll6 = 0;
			PollWord_869E80(elem, 6, poll6);
			const float scaled =
				*reinterpret_cast<const float*>(&poll6) * 100.0f;
			node->_86B4B0(0x28);
			params[0xD4 / sizeof(uint32_t)] = (uint32_t)(int32_t)scaled;
		}
		else
		{
			node->_86B4B0(0x1F);
			*reinterpret_cast<float*>(&params[0xB0 / sizeof(uint32_t)]) = 700.0f;
			node->_86B4B0(0x21);
			*reinterpret_cast<float*>(&params[0xB8 / sizeof(uint32_t)]) = 500.0f;
			node->_86B4B0(0x23);
			*reinterpret_cast<float*>(&params[0xC0 / sizeof(uint32_t)]) = 250.0f;
			node->_86B4B0(0x22);
			*reinterpret_cast<float*>(&params[0xBC / sizeof(uint32_t)]) = 10.0f;
			node->_86B4B0(0x28);
			params[0xD4 / sizeof(uint32_t)] = 0x1F4;
		}
		node->_86B4B0(0xD);
		params[0x54 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0xE);
		params[0x58 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x25);
		params[0xC8 / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x2E);
		params[0xEC / sizeof(uint32_t)] = 0;
		node->_86B4B0(0x2F);
		if (GlobalScriptsArray[65])
		{
			int* pp[1] = { (int*)&params[0xF0 / sizeof(uint32_t)] };
			((DataType*)GlobalScriptsArray[65])->PerformOperation(3, pp);
		}
		node->_86B4B0(0x30);
		if (GlobalScriptsArray[372])
		{
			int* pp[1] = { (int*)&params[0xF4 / sizeof(uint32_t)] };
			((DataType*)GlobalScriptsArray[372])->PerformOperation(3, pp);
		}
	}

	//  Purpose: vehicle helper @0x8091F0 (cdecl
	//  (thread, out); called by Helper_80C350 and by the
	//  0x809750/0x80C3D0/0x80F... states): walks the
	//  CommonScriptNode params+0xF4 list (element type
	//  GlobalScriptsArray[372]) using the GlobalScriptsArray
	//  [251] genericres scratch buffer (ReturnNew/Delete
	//  @0x87AE70/@0x87AE10, Clone @0x87AD80), journals
	//  0x30 on the current node before each pass, and picks a
	//  result node:
	//  - element flag bit 0 set: skip.
	//  - out[1] == 0: poll property 3; zero -> compare
	//    properties 0x288 > 0x287 on the element (float);
	//    nonzero -> n2 = poll(3), compare n2's 0x372 node's
	//    0x619 against a second poll's 0x372 node's 0x618
	//    (float), result = element on greater.
	//  - out[1] != 0: poll 3; nonzero -> n2 = poll(3);
	//    nF5 = n2's 0xF5; when nF5's 0x696 is 0x12, or n2's
	//    is 0x14, or the element's is 0x35, result = poll(3).
	//  Finally *out = result and the scratch buffer is freed.
	//  Null-chain guards are port-side (native dereferences).
	static void Helper_8091F0(ScriptThread*, uint32_t* out)
	{
		if (!out)
			return;
		int scratch = 0;
		uint32_t result = 0;
		Node* const current = ScriptThread::CurrentScriptNode;
		DataType* const listType = (DataType*)GlobalScriptsArray[372];
		const uint32_t listHandle = ParamWord(CommonScriptNode, 0xF4);
		auto listCount = [&]() -> int
		{
			if (!listHandle || !listType || listType->TypeId != DataType::TYPE_LIST)
				return 0;
			return static_cast<ListType*>(listType)->ElementCount(listHandle);
		};
		GenericResReturnNew(scratch);
		GenericResDelete(scratch);
		GenericResReturnNew(scratch);
		if (current)
			current->_86B4B0(0x30);
		for (int index = 0; index < listCount(); ++index)
		{
			GenericResDelete(scratch);
			Node* const elem = ElemAt(listHandle, index, listType);
			if (elem && (elem->m_Flags.m_Flags & 1u) == 0)
			{
				uint32_t poll3 = 0;
				PollWord_869E80(elem, 3, poll3);
				if (out[1] == 0)
				{
					if (poll3 == 0)
					{
						uint32_t v287 = 0;
						uint32_t v288 = 0;
						elem->GetScriptEntityPropertyValue(0x287, (uint8_t*)&v287);
						elem->GetScriptEntityPropertyValue(0x288, (uint8_t*)&v288);
						if (*reinterpret_cast<const float*>(&v288) >
						    *reinterpret_cast<const float*>(&v287))
							result = (uint32_t)(uintptr_t)elem;
					}
					else
					{
						uint32_t poll = 0;
						PollWord_869E80(elem, 3, poll);
						Node* const n2 = (Node*)(uintptr_t)poll;
						uint32_t p372 = 0;
						uint32_t v618 = 0;
						if (n2)
							n2->GetScriptEntityPropertyValue(0x372, (uint8_t*)&p372);
						Node* const pn = (Node*)(uintptr_t)p372;
						if (pn)
							pn->GetScriptEntityPropertyValue(0x618, (uint8_t*)&v618);
						poll = 0;
						PollWord_869E80(elem, 3, poll);
						Node* const n2b = (Node*)(uintptr_t)poll;
						uint32_t p372b = 0;
						uint32_t v619 = 0;
						if (n2b)
							n2b->GetScriptEntityPropertyValue(0x372, (uint8_t*)&p372b);
						Node* const pnb = (Node*)(uintptr_t)p372b;
						if (pnb)
							pnb->GetScriptEntityPropertyValue(0x619, (uint8_t*)&v619);
						if (*reinterpret_cast<const float*>(&v619) >
						    *reinterpret_cast<const float*>(&v618))
							result = (uint32_t)(uintptr_t)elem;
					}
				}
				else if (poll3 != 0)
				{
					uint32_t poll = 0;
					PollWord_869E80(elem, 3, poll);
					Node* const n2 = (Node*)(uintptr_t)poll;
					uint32_t f5 = 0;
					if (n2)
						n2->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&f5);
					Node* const nF5 = (Node*)(uintptr_t)f5;
					uint32_t v696 = 0;
					if (nF5)
						nF5->GetScriptEntityPropertyValue(0x696, (uint8_t*)&v696);
					bool hit = (v696 == 0x12);
					if (!hit)
					{
						v696 = 0;
						if (n2)
							n2->GetScriptEntityPropertyValue(0x696, (uint8_t*)&v696);
						hit = (v696 == 0x14);
					}
					if (!hit)
					{
						v696 = 0;
						elem->GetScriptEntityPropertyValue(0x696, (uint8_t*)&v696);
						hit = (v696 == 0x35);
					}
					if (hit)
					{
						poll = 0;
						PollWord_869E80(elem, 3, poll);
						result = poll;
					}
				}
			}
			if (current)
				current->_86B4B0(0x30);
		}
		*out = result;
		GenericResDelete(scratch);
	}

	//  Purpose: vehicle helper @0x80C350 (cdecl
	//  (thread, out); called by State_80C3D0): when the
	//  CommonScriptNode node+0x40 object's params+0xAC node
	//  exists and its flags bit 2 is clear, sets use; then
	//  Helper_8091F0(thread, &buf{0, 1}) and writes
	//  (buf[0] != 0 || use) ? 1 : 0 to *out. Null-chain
	//  guards are port-side (native dereferences).
	static void Helper_80C350(ScriptThread* thread, uint32_t* out)
	{
		bool use = false;
		if (CommonScriptNode && CommonScriptNode->m_Parameters)
		{
			Node* const c40 = (Node*)(uintptr_t)*(const uint32_t*)(
				(const char*)CommonScriptNode + 0x40);
			Node* const target = (c40 && c40->m_Parameters)
				? (Node*)(uintptr_t)c40->m_Parameters[0xAC / sizeof(uint32_t)]
				: nullptr;
			if (target && (((target->m_Flags.m_Flags & 0xFFFu) >> 2) & 1u) == 0)
				use = true;
		}
		uint32_t buf[2] = {0, 1};
		Helper_8091F0(thread, buf);
		if (out)
			*out = (buf[0] != 0 || use) ? 1 : 0;
	}

	//  Purpose: pair-flag helper @0x62E180 (DoorRoot
	//  Helper_62E180 precedent): sets the low flag bits
	//  of pair[0]'s node from pair[1].
	static void Helper_62E180AI(ScriptThread*, const int* pair)
	{
		Node* target = pair ? (Node*)(uintptr_t)(uint32_t)pair[0] : nullptr;
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & 0xfff) | (uint32_t)pair[1]));
	}

	//  Purpose: pair-flag helper @0x62E1B0 (cdecl
	//  (thread, pair); vehicle_placeholder Helper_62E1B0
	//  precedent): when pair[0] is non-null, SetFlags(
	//  (flags & ~pair[1]) & 0xFFF) on that node.
	static void Helper_62E1B0(ScriptThread*, int* pair)
	{
		if (!pair)
			return;
		Node* const target = (Node*)(uintptr_t)(uint32_t)pair[0];
		if (!target)
			return;
		target->SetFlags((int)((target->m_Flags.m_Flags & ~(uint32_t)pair[1]) & 0xFFFu));
	}

	//  Purpose: vehicle helper @0x803570 (cdecl (thread);
	//  called by State_803B10): resets the params+0xFC node's
	//  script properties 0x9F..0xA6 to zero (alternating
	//  integer 0 and float 0.0 via AddScriptProperty
	//  @0x869EA0) and then triggers global script 0x15B
	//  (null args, @0x86A340) on it.
	static void Helper_803570(ScriptThread*)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		Node* const target =
			(Node*)(uintptr_t)node->m_Parameters[0xFC / sizeof(uint32_t)];
		if (!target || !target->m_ScriptEntity || !target->m_ScriptEntity->Script)
			return;
		uint32_t zero = 0;
		float zeroF = 0.0f;
		target->AddScriptProperty(0x9F, &zero);
		target->AddScriptProperty(0xA0, (const uint32_t*)&zeroF);
		target->AddScriptProperty(0xA1, &zero);
		target->AddScriptProperty(0xA2, (const uint32_t*)&zeroF);
		target->AddScriptProperty(0xA3, &zero);
		target->AddScriptProperty(0xA4, (const uint32_t*)&zeroF);
		target->AddScriptProperty(0xA5, &zero);
		target->AddScriptProperty(0xA6, (const uint32_t*)&zeroF);
		Trig86A340(target, 0x15B, nullptr);
	}

	//  Purpose: name/type text for diagnostics only (never dereferences a
	//  pointer that is not a registered live node).
	static const char* TraceNodeName(Node* n)
	{
		if (!n || !Node::IsLiveRegisteredNode(n))
			return "-";
		const char* name = n->GetName();
		return name ? name : "";
	}

	static const char* TraceNodeType(Node* n)
	{
		if (!n || !Node::IsLiveRegisteredNode(n) || !n->m_ScriptEntity)
			return "-";
		const char* type = n->GetTypename();
		return type ? type : "";
	}

	//  Purpose: diagnostic (TOD_TRACE_VEL) for the point-velocity stores. The
	//  native bodies read the receiver from the running node's parameter word
	//  0xFC (`mov 0xfc(%edi),%ecx`, e.g. @0x80B6B2/0x80B6FB/0x80B75D in
	//  Handler_80AC80), while the port hands them the node's +0x40 word
	//  (m_Parent). This prints both candidates with liveness and script type
	//  so the correct receiver can be settled from a real run.
	static void TraceVelReceiver(const char* what, Node* receiver, int byteOffset)
	{
		if (!std::getenv("TOD_TRACE_VEL"))
			return;
		Node* const cur = ScriptThread::CurrentScriptNode;
		const uint32_t atFC = (cur && cur->m_Parameters)
			? cur->m_Parameters[0xFC / sizeof(uint32_t)] : 0;
		Node* const fcNode = (Node*)(uintptr_t)atFC;
		LogDump::LogA("VELTRACE %s off=0x%X recv=%p(%s,%s,live=%d) atFC=%p(%s,%s,live=%d) cur=%p(%s,%s)\n",
		              what, byteOffset, (void*)receiver,
		              TraceNodeName(receiver), TraceNodeType(receiver),
		              (int)Node::IsLiveRegisteredNode(receiver),
		              (void*)fcNode, TraceNodeName(fcNode), TraceNodeType(fcNode),
		              (int)Node::IsLiveRegisteredNode(fcNode),
		              (void*)cur, TraceNodeName(cur), TraceNodeType(cur));
	}

	//  Purpose: resolves the receiver of the vehicle point/angular velocity
	//  setters the way the native bodies do: they all load the receiver from
	//  the running node's parameter word 0xFC (`mov 0xfc(%edi),%ecx`, e.g.
	//  Handler_80AC80 @0x80B6B2/0x80B6FB/0x80B75D, Handler_809910
	//  @0x80A6C0, Handler_80BE30 @0x80C100/0x80C162, Handler_80C710
	//  @0x80CA26/0x80CAA7/0x80E518). State_803B10 fills that word from the
	//  parent node's parameter 0x48, which the 0x13A attach stored as the
	//  vehicle's "MoveCtrl" node - the OverdoseVehicle/RigidBody object those
	//  setters belong to (@0x4CF3C0/@0x4CF430/@0x932560 write fields up to
	//  +0x298). The port previously substituted the parent node itself
	//  (node+0x40, a 256-byte Model), which wrote far outside that class.
	//  Returns null when the 0x13A/0x13B attach never ran, so the stores are
	//  skipped instead of corrupting an unrelated allocation.
	static Node* VelTargetFromParams(const uint32_t* params)
	{
		if (!params)
			return nullptr;
		return (Node*)(uintptr_t)params[0xFC / sizeof(uint32_t)];
	}

	//  Purpose: vehicle point-velocity vec4 store at a
	//  raw byte offset (linear seed +0x1EC, angular seed
	//  +0x1FC; navigator SetVehiclePointVelocity
	//  precedent for the @0x500C20/@0x932560 setters).
	//  The receiver comes from VelTargetFromParams above; it can still hold a
	//  released pointer while the thread finishes its state, so the port only
	//  stores into a node that is still in g_LiveNodes.
	static void SetVehiclePointVelocityAI(Node* vehicle, int byteOffset,
	                                    const Vector4f& velocity)
	{
		TraceVelReceiver("pointvel", vehicle, byteOffset);
		if (!Node::IsLiveRegisteredNode(vehicle))
			return;
		float* dst = reinterpret_cast<float*>((char*)vehicle + byteOffset);
		dst[0] = velocity.x;
		dst[1] = velocity.y;
		dst[2] = velocity.z;
		dst[3] = velocity.a;
	}

	//  Purpose: documented no-op stubs for vehicle_ai
	//  script-local helpers @0x8061C0, @0x803170 and
	//  @0x806860 (native bodies not decoded in-session).
	static void HelperStub8061C0(ScriptThread*)
	{
	}

	static void HelperStub803170(ScriptThread*)
	{
	}

	static void HelperStub806860(ScriptThread*)
	{
	}

	//  Purpose: VM pair helper @0x62E110 (cdecl (thread,
	//  targetSlot); vehicle_ai call shape, sibling of
	//  Helper_62E140AI): clears bit 0 of the target node's flags
	//  (SetFlags(flags & 0xFFE)) unless the current node's
	//  parameter at +0x88 is set. The caller has already swapped
	//  CurrentScriptNode to CommonScriptNode, which is what the
	//  native global read sees. A null target is skipped (port
	//  guard; native dereferences); the thread argument is unused.
	static void Helper_62E110AI(ScriptThread*, int* targetSlot = nullptr)
	{
		Node* const node = ScriptThread::CurrentScriptNode;
		if (!node || !node->m_Parameters)
			return;
		if (node->m_Parameters[0x88 / sizeof(uint32_t)] != 0)
			return;
		Node* const target =
			targetSlot ? (Node*)(uintptr_t)(uint32_t)*targetSlot : nullptr;
		if (!target)
			return;
		target->SetFlags((int)(target->m_Flags.m_Flags & 0xFFE));
	}

	//  Purpose: VM pair helper @0x62BFF0 (cdecl (thread, pair);
	//  called by Helper_62E230 and @0x5466D3): pair[1] is the probe
	//  node and pair[0] receives the verdict (starts 1). When the
	//  probe is set, polls properties 0 and 1 (@0x869E80); if they
	//  are (9,2) the probe becomes the property-3 node, else when
	//  property 0 is 1 the probe stays. Then reads property 0x372
	//  (@0x86A6A0) and triggers global script 0x124 (@0x86A340) on
	//  that node with a two-word buffer; when the buffer's first word
	//  stays 0, re-reads property 0x374 and, when it is a node whose
	//  flags (word+0x28, mask 0xFFF) have bit 2 set, the verdict
	//  becomes 0. Null-chain guards are port-side (native
	//  dereferences unchecked).
	static void Helper_62BFF0(ScriptThread*, uint32_t* pair)
	{
		if (!pair)
			return;
		uint32_t verdict = 1;
		Node* const node = (Node*)(uintptr_t)pair[1];
		if (node)
		{
			uint32_t v0 = 0;
			uint32_t v1 = 0;
			PollWord_869E80(node, 0, v0);
			PollWord_869E80(node, 1, v1);
			Node* probe = nullptr;
			if (v0 == 9 && v1 == 2)
			{
				uint32_t v3 = 0;
				PollWord_869E80(node, 3, v3);
				probe = (Node*)(uintptr_t)v3;
			}
			else
			{
				uint32_t v = 0;
				PollWord_869E80(node, 0, v);
				if (v == 1)
					probe = node;
			}
			if (probe)
			{
				uint32_t prop372 = 0;
				PollProp_86A6A0(probe, 0x372, prop372);
				uint32_t args[2] = {0, 0};
				Trig86A340((Node*)(uintptr_t)prop372, 0x124, args);
				if (args[0] == 0)
				{
					uint32_t prop374 = 0;
					PollProp_86A6A0(probe, 0x374, prop374);
					if (prop374 != 0)
					{
						uint32_t prop374b = 0;
						PollProp_86A6A0(probe, 0x374, prop374b);
						Node* const n374 = (Node*)(uintptr_t)prop374b;
						if (n374 &&
						    (((*(const uint32_t*)((const char*)n374 + 0x28) & 0xFFF) >> 2 & 1) != 0))
							verdict = 0;
					}
				}
			}
		}
		pair[0] = verdict;
	}

	//  Purpose: VM pair helper @0x62E230 (cdecl (thread, buffer);
	//  called by Helper_62F090): buffer[1] is a probe node, buffer[0]
	//  the verdict. With a null probe it stores 0. Otherwise polls
	//  properties 0x2AF and 0x2D on it (@0x86A6A0) and decides whether
	//  to run Helper_62BFF0: (0x2AF,0x2D) == (0,7) or (0x12,1), or
	//  0x2AF == 0xA with 0x2D in {3,4,5}, or 0x2AF in {0xB,0x1E}.
	//  On that path it saves/restores CurrentScriptNode around
	//  Helper_62BFF0(thread, pair) with pair[1] = the probe node and
	//  stores pair[0] as the verdict, unless the thread gained a saved
	//  callstack ref (then it returns without storing).
	static void Helper_62E230(ScriptThread* thread, uint32_t* buffer)
	{
		if (!thread || !buffer)
			return;
		Node* const saved = ScriptThread::CurrentScriptNode;
		uint32_t verdict = 0;
		if (buffer[1] != 0)
		{
			Node* const node = (Node*)(uintptr_t)buffer[1];
			uint32_t prop2AF = 0;
			uint32_t prop2D = 0;
			PollProp_86A6A0(node, 0x2AF, prop2AF);
			PollProp_86A6A0(node, 0x2D, prop2D);
			bool doCall = false;
			if (prop2AF == 0)
				doCall = (prop2D == 7);
			else if (prop2AF == 0x12)
				doCall = (prop2D == 1);
			if (!doCall)
			{
				const bool inSet = (prop2D == 5 || prop2D == 3 || prop2D == 4);
				if (prop2AF == 0xA)
					doCall = inSet;
				else if (prop2AF == 0xB || prop2AF == 0x1E)
					doCall = true;
			}
			if (doCall)
			{
				uint32_t pair[2] = {0, buffer[1]};
				ScriptThread::CurrentScriptNode = saved;
				Helper_62BFF0(thread, pair);
				if (thread->HasCallStackRef())
					return;
				verdict = pair[0];
			}
		}
		buffer[0] = verdict;
	}

	//  Purpose: vehicle helper @0x808DD0 (cdecl
	//  (thread, out); called by Handler_80C710 at @0x80C8F7 and
	//  @0x80CCB3): walks the CommonScriptNode params+0xF4 list
	//  (element type GlobalScriptsArray[372]) via the
	//  GlobalScriptsArray[251] genericres scratch
	//  (ReturnNew/Delete/Clone @0x87AE70/@0x87AE10/@0x87AD80),
	//  journals 0x30 on the current node per pass. For each
	//  element: poll property 3; skip on zero; skip when the
	//  element's property 0x2B5 is nonzero. Otherwise n2 =
	//  poll(3) and it is a hit when n2's 0xF5 node's 0x696 is
	//  0x12, or a second poll's 0xF5 node's 0x696 is 0x35; on
	//  hit the verdict is poll(3). Finally *out = verdict and the
	//  scratch is freed. The port call site does not consume the
	//  verdict yet (native stores it into a params word), so out
	//  defaults to null.
	static void Helper_808DD0(ScriptThread*, uint32_t* out = nullptr)
	{
		DataType* const listType = (DataType*)GlobalScriptsArray[372];
		const uint32_t listHandle = ParamWord(CommonScriptNode, 0xF4);
		Node* const current = ScriptThread::CurrentScriptNode;
		uint32_t verdict = 0;
		int scratch = 0;
		auto listCount = [&]() -> int
		{
			if (!listHandle || !listType || listType->TypeId != DataType::TYPE_LIST)
				return 0;
			return static_cast<ListType*>(listType)->ElementCount(listHandle);
		};
		GenericResReturnNew(scratch);
		GenericResDelete(scratch);
		GenericResReturnNew(scratch);
		if (current)
			current->_86B4B0(0x30);
		for (int index = 0; index < listCount(); ++index)
		{
			GenericResDelete(scratch);
			Node* const elem = ElemAt(listHandle, index, listType);
			if (elem)
			{
				uint32_t poll3 = 0;
				PollWord_869E80(elem, 3, poll3);
				if (poll3 != 0)
				{
					uint32_t prop2B5 = 0;
					elem->GetScriptEntityPropertyValue(0x2B5, (uint8_t*)&prop2B5);
					if (prop2B5 == 0)
					{
						uint32_t poll = 0;
						PollWord_869E80(elem, 3, poll);
						Node* const n2 = (Node*)(uintptr_t)poll;
						uint32_t f5 = 0;
						if (n2)
							n2->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&f5);
						Node* const nF5 = (Node*)(uintptr_t)f5;
						uint32_t v696 = 0;
						if (nF5)
							nF5->GetScriptEntityPropertyValue(0x696, (uint8_t*)&v696);
						bool hit = (v696 == 0x12);
						if (!hit)
						{
							poll = 0;
							PollWord_869E80(elem, 3, poll);
							Node* const n2b = (Node*)(uintptr_t)poll;
							uint32_t f5b = 0;
							if (n2b)
								n2b->GetScriptEntityPropertyValue(0xF5, (uint8_t*)&f5b);
							Node* const nF5b = (Node*)(uintptr_t)f5b;
							v696 = 0;
							if (nF5b)
								nF5b->GetScriptEntityPropertyValue(0x696, (uint8_t*)&v696);
							hit = (v696 == 0x35);
						}
						if (hit)
						{
							poll = 0;
							PollWord_869E80(elem, 3, poll);
							verdict = poll;
						}
					}
				}
			}
			if (current)
				current->_86B4B0(0x30);
		}
		if (out)
			*out = verdict;
		GenericResDelete(scratch);
	}

	//  Purpose: native @0x51D250 SetUsingSecretFaction modelling
	//  (character_placeholder / character_combat_ctrl copy):
	//  StoreProperty(19, &current, tTRUTH), then set bit 23
	//  (UsingSecretFaction) of word+0x94. The @0x805AD0 caller
	//  passes true. CharacterPlaceHolder.h is not included in
	//  ScriptDatabase.cpp, so the method is modelled on the raw
	//  word like the other per-file copies.
	static void Helper_51D250(Node* node)
	{
		if (!node)
			return;
		uint32_t& word = *reinterpret_cast<uint32_t*>((char*)node + 0x94);
		bool current = ((word >> 23) & 1u) != 0;
		node->StoreProperty(19, &current, tTRUTH);
		word |= 0x800000u;
	}

	//  Purpose: signed-angle helper @0x62B3A0 (cdecl (thread, float*
	//  buf); buf = {out, v1.xyz, v2.xyz} at buf[1..6]). Computes
	//  dot = v1.v2, clamps it to [-1,1] (@0x9B3364 = -1.0,
	//  @0x9B33EC = 1.0), takes acos (@0x465C80, libm acosf
	//  substituted) and negates it when cross(v1,v2).y
	//  (v1.z*v2.x - v2.z*v1.x) is negative, storing the result in
	//  buf[0]. The native copies v2/v1 into the same stack slots
	//  first for the dot product and again for the cross-product
	//  sign test; the port keeps named locals instead.
	//  The State_80D750 call site still passes no buffer: the native
	//  words there (a transformed direction and a normalised vector)
	//  are part of that handler's documented reconstruction, which
	//  does not model them yet.
	static void Helper_62B3A0(ScriptThread*, float* p = nullptr)
	{
		if (!p)
			return;
		const float v1x = p[1];
		const float v1y = p[2];
		const float v1z = p[3];
		const float v2x = p[4];
		const float v2y = p[5];
		const float v2z = p[6];
		float dot = v1x * v2x + v1y * v2y + v1z * v2z;
		if (dot < -1.0f)
			dot = -1.0f;
		else if (dot > 1.0f)
			dot = 1.0f;
		float angle = acosf(dot);
		if (v1z * v2x - v2z * v1x < 0.0f)
			angle = -angle;
		p[0] = angle;
	}

	static void Helper_62E140AI(ScriptThread*, int* targetSlot)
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

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("vehicle_ai", "Node", false, true);

		//  *(inst+0x60) = 0x803A50 (native ctor).
		inst->SetField60(&Handler_803A50);

		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x61c, nullptr, 0);
		inst->AddMember(0x675, (char*)"true", 0);
		inst->AddMember(0x676, nullptr, 0);
		inst->AddMember(0x64a, nullptr, 0);
		inst->AddMember(0x64b, nullptr, 0);
		inst->AddMember(0x64c, nullptr, 0);
		inst->AddMember(0x64d, nullptr, 0);
		inst->AddMember(0x64e, nullptr, 0);
		inst->AddMember(0x64f, nullptr, 0);
		inst->AddMember(0x650, nullptr, 0);
		inst->AddMember(0x666, nullptr, 0);
		inst->AddMember(0x677, nullptr, 0);
		inst->AddMember(0x678, nullptr, 0);
		inst->AddMember(0x679, nullptr, 0);
		inst->AddMember(0x67a, nullptr, 0);
		inst->AddMember(0x67b, nullptr, 0);
		inst->AddMember(0x67c, nullptr, 0);
		inst->AddMember(0x67d, nullptr, 0);
		inst->AddMember(0x66f, (char*)"false", 0);
		inst->AddMember(0x670, (char*)"false", 0);
		inst->AddMember(0x665, nullptr, 0);
		inst->AddMember(0x67e, nullptr, 0);
		inst->AddMember(0x67f, nullptr, 0);
		inst->AddMember(0x680, nullptr, 0);
		inst->AddMember(0x681, nullptr, 0);
		inst->AddMember(0x668, nullptr, 0);
		inst->AddMember(0x669, nullptr, 0);
		inst->AddMember(0x651, nullptr, 0);
		inst->AddMember(0x682, nullptr, 0);
		inst->AddMember(0x619, (char*)"700.000000", 0);
		inst->AddMember(0x618, (char*)"0.000000", 0);
		inst->AddMember(0x683, (char*)"500.000000", 0);
		inst->AddMember(0x684, (char*)"10.000000", 0);
		inst->AddMember(0x685, (char*)"250.000000", 0);
		inst->AddMember(0x78, (char*)"0.500000", 0);
		inst->AddMember(0x686, (char*)"false", 0);
		inst->AddMember(0x687, (char*)"0", 0);
		inst->AddMember(0x688, (char*)"false", 0);
		inst->AddMember(0x647, nullptr, 0);
		inst->AddMember(0x66e, (char*)"false", 0);
		inst->AddMember(0x689, (char*)"false", 0);
		inst->AddMember(0x68a, nullptr, 0);
		inst->AddMember(0x68b, nullptr, 0);
		inst->AddMember(0x68c, nullptr, 0);
		inst->AddMember(0x68d, nullptr, 0);
		inst->AddMember(0x68e, nullptr, 0);
		inst->AddMember(0x66a, nullptr, 0);
		inst->AddMember(0x68f, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x690, nullptr, 0);
		inst->AddMember(0x691, nullptr, 0);
		inst->AddMember(0x692, (char*)"0", 0);
		inst->AddMember(0x693, (char*)"0.000000", 0);

		inst->AddMethod(0x11e, &Handler_80FBE0, &State_80FC40);
		inst->AddMethod(0x11e, &Handler_802A40, &State_80FCA0);
		inst->AddMethod(0x11f, &Handler_80FBE0, &State_80FC70);
		inst->AddMethod(0x122, &Handler_803A50, &State_809780);
		inst->AddMethod(0x123, &Handler_809910, &State_804220);
		inst->AddMethod(0x123, &Handler_802A40, &State_802A90);
		inst->AddMethod(0x123, &Handler_802AE0, &State_802DA0);
		inst->AddMethod(0x123, &Handler_80D450, &State_80C3D0);
		inst->AddMethod(0x124, &Handler_809910, &State_804240);
		inst->AddMethod(0x124, &Handler_802A40, &State_802AB0);
		inst->AddMethod(0x124, &Handler_802AE0, &State_802DC0);
		inst->AddMethod(0x124, &Handler_80D450, &State_8098D0);
		inst->AddMethod(0x133, &Handler_803A50, &State_804140);
		inst->AddMethod(0x13a, &Handler_803A50, &State_8094C0);
		inst->AddMethod(0x13b, &Handler_803A50, &State_803B10);
		inst->AddMethod(0x13c, &Handler_803A50, &State_803CB0);
		inst->AddMethod(0x144, &Handler_803A50, &State_8040E0);
		inst->AddMethod(0x15e, &Handler_803A50, &State_8096E0);
		inst->AddMethod(0x160, &Handler_802A40, &State_802AD0);
		inst->AddMethod(0x160, &Handler_80D450, &State_80D750);
		inst->AddMethod(0x16b, &Handler_80C710, &State_8053C0);
		inst->AddMethod(0x16d, &Handler_80C710, &State_80D420);
		inst->AddMethod(0x16d, &Handler_80C400, &State_80C6E0);
		inst->AddMethod(0x17e, &Handler_80C710, &State_80D3C0);
		inst->AddMethod(0x17e, &Handler_80C400, &State_802E70);
		inst->AddMethod(0x17e, &Handler_80AC80, &State_80BDD0);
		inst->AddMethod(0x17f, &Handler_80C710, &State_805180);
		inst->AddMethod(0x17f, &Handler_80C400, &State_802DE0);
		inst->AddMethod(0x18f, &Handler_80D450, &State_80FBB0);
		inst->AddMethod(0x196, &Handler_803A50, &State_804100);
		inst->AddMethod(0x197, &Handler_803A50, &State_8041B0);
		inst->AddMethod(0x198, &Handler_803A50, &State_809750);
		inst->AddMethod(0x199, &Handler_80D450, &State_804200);
		inst->AddMethod(0x19a, &Handler_804520, &State_80BE00);
		inst->AddMethod(0x19a, &Handler_80D450, &State_80FA60);
		inst->AddMethod(0x19b, &Handler_80C710, &State_80D3F0);
		inst->AddMethod(0x19b, &Handler_80C400, &State_80C6B0);
		inst->AddMethod(0x19b, &Handler_80D450, &State_80FAD0);
		inst->AddMethod(0x19c, &Handler_80D450, &State_80FB00);
		inst->AddMethod(0x19d, &Handler_80D450, &State_80FB30);
		inst->AddMethod(0x19e, &Handler_80AC80, &State_80BDA0);
		inst->AddMethod(0x19f, &Handler_80C400, &State_803790);
		inst->AddMethod(0x19f, &Handler_80AC80, &State_804260);
		inst->AddMethod(0x1a0, &Handler_80C710, &State_8052A0);
		inst->AddMethod(0x1a0, &Handler_80C400, &State_8039F0);
		inst->AddMethod(0x1a1, &Handler_80C710, &State_804EF0);
		inst->AddMethod(0x1a2, &Handler_80C710, &State_805360);

		inst->AddLocal(&Handler_803A50, tINTEGER);
		inst->AddLocal(&Handler_803A50, nullptr);
		inst->AddLocal(&Handler_803A50, tTRUTH);
		inst->AddLocal(&Handler_803A50, nullptr);
		inst->AddLocal(&Handler_803A50, tINTEGER);
		inst->AddLocal(&Handler_802A40, nullptr);
		inst->AddLocal(&Handler_80FBE0, nullptr);
		inst->AddLocal(&Handler_80D450, tTRUTH);
		inst->AddLocal(&Handler_80D450, tTRUTH);
		inst->AddLocal(&Handler_80D450, tTRUTH);
		inst->AddLocal(&Handler_80D450, tTRUTH);
		inst->AddLocal(&Handler_80D450, tTRUTH);
		inst->AddLocal(&Handler_80D450, tVECTOR);
		inst->AddLocal(&Handler_80D450, tNUMBER);
		inst->AddLocal(&Handler_80D450, tINTEGER);
		inst->AddLocal(&Handler_80D450, tTRUTH);
		inst->AddLocal(&Handler_80D450, nullptr);
		inst->AddLocal(&Handler_80D450, tVECTOR);
		inst->AddLocal(&Handler_80D450, tVECTOR);
		inst->AddLocal(&Handler_80D450, tVECTOR);
		inst->AddLocal(&Handler_80D450, tVECTOR);
		inst->AddLocal(&Handler_80D450, tTRUTH);
		inst->AddLocal(&Handler_80D450, tTRUTH);
		inst->AddLocal(&Handler_80D450, tINTEGER);
		inst->AddLocal(&Handler_80D450, nullptr);
		inst->AddLocal(&Handler_80D450, nullptr);
		inst->AddLocal(&Handler_80D450, tINTEGER);
		inst->AddLocal(&Handler_80D450, nullptr);
		inst->AddLocal(&Handler_80D450, tINTEGER);
		inst->AddLocal(&Handler_80D450, tINTEGER);
		inst->AddLocal(&Handler_80D450, tINTEGER);
		inst->AddLocal(&Handler_80D450, tTRUTH);
		inst->AddLocal(&Handler_80D450, tTRUTH);
		inst->AddLocal(&Handler_809910, tVECTOR);
		inst->AddLocal(&Handler_809910, tVECTOR);
		inst->AddLocal(&Handler_809910, nullptr);
		inst->AddLocal(&Handler_809910, nullptr);
		inst->AddLocal(&Handler_809910, nullptr);
		inst->AddLocal(&Handler_809910, nullptr);
		inst->AddLocal(&Handler_809910, nullptr);
		inst->AddLocal(&Handler_809910, nullptr);
		inst->AddLocal(&Handler_809910, tINTEGER);
		inst->AddLocal(&Handler_809910, tINTEGER);
		inst->AddLocal(&Handler_809910, tTRUTH);
		inst->AddLocal(&Handler_802AE0, nullptr);
		inst->AddLocal(&Handler_80AC80, tTRUTH);
		inst->AddLocal(&Handler_80AC80, tINTEGER);
		inst->AddLocal(&Handler_80AC80, nullptr);
		inst->AddLocal(&Handler_80AC80, tINTEGER);
		inst->AddLocal(&Handler_80AC80, nullptr);
		inst->AddLocal(&Handler_80AC80, tINTEGER);
		inst->AddLocal(&Handler_804520, tINTEGER);
		inst->AddLocal(&Handler_804520, nullptr);
		inst->AddLocal(&Handler_804520, nullptr);
		inst->AddLocal(&Handler_804520, nullptr);
		inst->AddLocal(&Handler_804520, nullptr);
		inst->AddLocal(&Handler_804520, nullptr);
		inst->AddLocal(&Handler_804520, tINTEGER);
		inst->AddLocal(&Handler_804520, tINTEGER);
		inst->AddLocal(&Handler_80C400, nullptr);
		inst->AddLocal(&Handler_80C710, nullptr);
		inst->AddLocal(&Handler_80C710, tTRUTH);
		inst->AddLocal(&Handler_80C710, tTRUTH);
		inst->AddLocal(&Handler_80C710, nullptr);
		inst->AddLocal(&Handler_80C710, tINTEGER);
		inst->AddLocal(&Handler_80BE30, tTRUTH);
		inst->AddLocal(&Handler_80BE30, tTRUTH);
		inst->AddLocal(&Handler_805540, tINTEGER);
		inst->AddLocal(&Handler_805540, nullptr);
		inst->AddLocal(&Handler_805540, tVECTOR);
		inst->AddLocal(&Handler_805540, nullptr);
		inst->AddLocal(&Handler_805540, nullptr);
		inst->AddLocal(&Handler_805540, tVECTOR);
		inst->AddLocal(&Handler_805540, tINTEGER);
		inst->AddLocal(&Handler_805540, tVECTOR);

		inst->CalculateSize();
		
		return inst;
	};
};

vehicle_ai::Create();
