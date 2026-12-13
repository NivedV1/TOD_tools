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
	//  Purpose: field_60 and thread handler and local proc @0x803A50 (methods 0x122, 0x133, 0x13a, 0x13b, 0x13c, 0x144, 0x15e, 0x196, 0x197, 0x198). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_803A50(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x80FBE0 (methods 0x11e, 0x11f). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_80FBE0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x802A40 (methods 0x11e, 0x123, 0x124, 0x160). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_802A40(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x809910 (methods 0x123, 0x124). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_809910(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x802AE0 (methods 0x123, 0x124). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_802AE0(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x80D450 (methods 0x123, 0x124, 0x160, 0x18f, 0x199, 0x19a, 0x19b, 0x19c, 0x19d). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_80D450(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x80C710 (methods 0x16b, 0x16d, 0x17e, 0x17f, 0x19b, 0x1a0, 0x1a1, 0x1a2). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_80C710(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x80C400 (methods 0x16d, 0x17e, 0x17f, 0x19b, 0x19f, 0x1a0). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_80C400(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x80AC80 (methods 0x17e, 0x19e, 0x19f). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_80AC80(ScriptThread*)
	{
	}

	//  Purpose: thread handler and local proc @0x804520 (methods 0x19a). TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_804520(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x80BE30. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_80BE30(ScriptThread*)
	{
	}

	//  Purpose: local proc @0x805540. TODO: body not yet ported (wave 3); empty stub until then.
	static void Handler_805540(ScriptThread*)
	{
	}

	//  Purpose: state handler @0x80FC40 for method(s) 0x11e.
	//  TODO: state body not yet ported (wave 3).
	static void State_80FC40(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80FCA0 for method(s) 0x11e.
	//  TODO: state body not yet ported (wave 3).
	static void State_80FCA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80FC70 for method(s) 0x11f.
	//  TODO: state body not yet ported (wave 3).
	static void State_80FC70(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x809780 for method(s) 0x122.
	//  TODO: state body not yet ported (wave 3).
	static void State_809780(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x804220 for method(s) 0x123.
	//  TODO: state body not yet ported (wave 3).
	static void State_804220(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x802A90 for method(s) 0x123.
	//  TODO: state body not yet ported (wave 3).
	static void State_802A90(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x802DA0 for method(s) 0x123.
	//  TODO: state body not yet ported (wave 3).
	static void State_802DA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80C3D0 for method(s) 0x123.
	//  TODO: state body not yet ported (wave 3).
	static void State_80C3D0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x804240 for method(s) 0x124.
	//  TODO: state body not yet ported (wave 3).
	static void State_804240(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x802AB0 for method(s) 0x124.
	//  TODO: state body not yet ported (wave 3).
	static void State_802AB0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x802DC0 for method(s) 0x124.
	//  TODO: state body not yet ported (wave 3).
	static void State_802DC0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8098D0 for method(s) 0x124.
	//  TODO: state body not yet ported (wave 3).
	static void State_8098D0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x804140 for method(s) 0x133.
	//  TODO: state body not yet ported (wave 3).
	static void State_804140(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8094C0 for method(s) 0x13a.
	//  TODO: state body not yet ported (wave 3).
	static void State_8094C0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x803B10 for method(s) 0x13b.
	//  TODO: state body not yet ported (wave 3).
	static void State_803B10(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x803CB0 for method(s) 0x13c.
	//  TODO: state body not yet ported (wave 3).
	static void State_803CB0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8040E0 for method(s) 0x144.
	//  TODO: state body not yet ported (wave 3).
	static void State_8040E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8096E0 for method(s) 0x15e.
	//  TODO: state body not yet ported (wave 3).
	static void State_8096E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x802AD0 for method(s) 0x160.
	//  TODO: state body not yet ported (wave 3).
	static void State_802AD0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80D750 for method(s) 0x160.
	//  TODO: state body not yet ported (wave 3).
	static void State_80D750(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8053C0 for method(s) 0x16b.
	//  TODO: state body not yet ported (wave 3).
	static void State_8053C0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80D420 for method(s) 0x16d.
	//  TODO: state body not yet ported (wave 3).
	static void State_80D420(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80C6E0 for method(s) 0x16d.
	//  TODO: state body not yet ported (wave 3).
	static void State_80C6E0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80D3C0 for method(s) 0x17e.
	//  TODO: state body not yet ported (wave 3).
	static void State_80D3C0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x802E70 for method(s) 0x17e.
	//  TODO: state body not yet ported (wave 3).
	static void State_802E70(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80BDD0 for method(s) 0x17e.
	//  TODO: state body not yet ported (wave 3).
	static void State_80BDD0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x805180 for method(s) 0x17f.
	//  TODO: state body not yet ported (wave 3).
	static void State_805180(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x802DE0 for method(s) 0x17f.
	//  TODO: state body not yet ported (wave 3).
	static void State_802DE0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80FBB0 for method(s) 0x18f.
	//  TODO: state body not yet ported (wave 3).
	static void State_80FBB0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x804100 for method(s) 0x196.
	//  TODO: state body not yet ported (wave 3).
	static void State_804100(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8041B0 for method(s) 0x197.
	//  TODO: state body not yet ported (wave 3).
	static void State_8041B0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x809750 for method(s) 0x198.
	//  TODO: state body not yet ported (wave 3).
	static void State_809750(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x804200 for method(s) 0x199.
	//  TODO: state body not yet ported (wave 3).
	static void State_804200(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80BE00 for method(s) 0x19a.
	//  TODO: state body not yet ported (wave 3).
	static void State_80BE00(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80FA60 for method(s) 0x19a.
	//  TODO: state body not yet ported (wave 3).
	static void State_80FA60(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80D3F0 for method(s) 0x19b.
	//  TODO: state body not yet ported (wave 3).
	static void State_80D3F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80C6B0 for method(s) 0x19b.
	//  TODO: state body not yet ported (wave 3).
	static void State_80C6B0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80FAD0 for method(s) 0x19b.
	//  TODO: state body not yet ported (wave 3).
	static void State_80FAD0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80FB00 for method(s) 0x19c.
	//  TODO: state body not yet ported (wave 3).
	static void State_80FB00(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80FB30 for method(s) 0x19d.
	//  TODO: state body not yet ported (wave 3).
	static void State_80FB30(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x80BDA0 for method(s) 0x19e.
	//  TODO: state body not yet ported (wave 3).
	static void State_80BDA0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x803790 for method(s) 0x19f.
	//  TODO: state body not yet ported (wave 3).
	static void State_803790(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x804260 for method(s) 0x19f.
	//  TODO: state body not yet ported (wave 3).
	static void State_804260(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8052A0 for method(s) 0x1a0.
	//  TODO: state body not yet ported (wave 3).
	static void State_8052A0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x8039F0 for method(s) 0x1a0.
	//  TODO: state body not yet ported (wave 3).
	static void State_8039F0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x804EF0 for method(s) 0x1a1.
	//  TODO: state body not yet ported (wave 3).
	static void State_804EF0(ScriptThread*, void*)
	{
	}

	//  Purpose: state handler @0x805360 for method(s) 0x1a2.
	//  TODO: state body not yet ported (wave 3).
	static void State_805360(ScriptThread*, void*)
	{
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

		//  TODO: unported 47 method handler(s) and 75 local(s) and field_60 handler (native @0x803A50).
		inst->CalculateSize();
		
		return inst;
	};
};

vehicle_ai::Create();
