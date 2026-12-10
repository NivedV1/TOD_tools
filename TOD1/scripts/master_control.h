// master_control script class.
//
// Native ctor 0x72EE70 in the unpacked EXE (objdump: the
// "master_control" string at 0x9C657C is pushed at 0x72EE9B and
// Scriptbaked ctor 0x48A530 is called at 0x72EEA2 with
// ("master_control" @0x9C657C, "Node" @0x9BDE64, 0, 1), i.e.
// ("master_control", "Node", false, true) as below; field_60 is
// stored at 0x72EEB8: movl $0x72BCE0,0x60(%esi)). Then 72 AddMember
// calls (0x48AF10; order/defaults verified against the ctor push
// triples and unchanged), 37 AddMethod calls (0x48A690; push order
// per triple is state, thread, id -- port AddMethod(id, thread,
// state)) and 13 AddLocal calls (0x48A700; push order is type,
// proc). Local types are the DataType* globals the ctor loads:
// [0xA3CEC4]=tTRUTH, [0xA3CEE0]=tEntity, [0xA3CEB8]=tINTEGER,
// [0xA3CEC0]=tNUMBER, [0xA3B884]=GlobalScriptsArray[56]
// ("s_waiting_decal"), [0xA3B8B4]=GlobalScriptsArray[68]
// ("s_waiting_particle").
//
// Registration-only round: every handler/body below is an env-gated
// (TOD_SCRIPT_TRACE) stub preserving native registration order and
// dispatch shape -- thread handlers pop their own frame, state
// bodies run the native DecreaseStateMessageCount (0x48CD50) tail --
// so a dispatched thread deterministically unwinds instead of
// executing unported gameplay logic. Stubbed native addresses are
// kept in the function names for follow-up ports; bodies are TODO.
class master_control : public Scriptbaked
{
public:
	static void Trace(const char* label)
	{
		static int logged = 0;
		static const bool enabled = std::getenv("TOD_SCRIPT_TRACE") != nullptr;
		if (enabled && logged < 400)
		{
			++logged;
			LogDump::LogA((char*)label);
		}
	}

	// Native 0x72BCE0 (field_60; thread handler for 13 methods,
	// AddLocal x5): body not ported yet; stub pops its own frame.
	static void Proc_72BCE0(ScriptThread* t)
	{
		Trace("[master_control] thread 0x72BCE0 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Native 0x72C650 (thread handler for 24 methods, AddLocal x8):
	// body not ported yet; stub pops its own frame.
	static void Proc_72C650(ScriptThread* t)
	{
		Trace("[master_control] thread 0x72C650 stub\n");
		if (t)
			t->PopFromCallstack();
	}

	// Native 0x72D7D0 (method id 0x125, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D7D0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D7D0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C580 (method id 0x13A, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72C580(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C580 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72BEC0 (method id 0x13C, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72BEC0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BEC0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C410 (method id 0x13D, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72C410(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C410 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C5A0 (method id 0x161, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72C5A0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C5A0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D5D0 (method id 0x183, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D5D0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D5D0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D560 (method id 0x194, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D560(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D560 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DFE0 (method id 0x1A0, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DFE0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DFE0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C160 (method id 0x1D6, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72C160(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C160 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72EDE0 (method id 0x1DA, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72EDE0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72EDE0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72BD60 (method id 0x1E7, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72BD60(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BD60 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D870 (method id 0x1EF, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D870(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D870 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D580 (method id 0x21B, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D580(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D580 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DD20 (method id 0x24E, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DD20(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DD20 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72E020 (method id 0x268, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72E020(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72E020 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D4D0 (method id 0x28F, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D4D0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D4D0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D910 (method id 0x290, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D910(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D910 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C250 (method id 0x2BE, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72C250(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C250 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72EE10 (method id 0x304, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72EE10(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72EE10 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D690 (method id 0x3A1, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D690(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D690 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D5F0 (method id 0x3A4, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D5F0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D5F0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DBE0 (method id 0x3D0, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DBE0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DBE0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DB30 (method id 0x3E1, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DB30(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DB30 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D540 (method id 0x40A, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D540(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D540 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72BD70 (method id 0x444, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72BD70(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BD70 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72BDE0 (method id 0x445, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72BDE0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BDE0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72BE50 (method id 0x446, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72BE50(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72BE50 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C100 (method id 0x447, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72C100(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C100 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72C630 (method id 0x448, thread Proc_72BCE0): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72C630(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72C630 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D500 (method id 0x449, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D500(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D500 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D520 (method id 0x44A, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D520(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D520 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72EE40 (method id 0x44B, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72EE40(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72EE40 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D730 (method id 0x44C, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D730(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D730 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72D9E0 (method id 0x44D, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72D9E0(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72D9E0 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DA90 (method id 0x44E, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DA90(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DA90 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72DC80 (method id 0x44F, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72DC80(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72DC80 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	// Native 0x72E070 (method id 0x450, thread Proc_72C650): body not
	// ported yet; stub runs the native DecreaseStateMessageCount tail.
	static void State_72E070(ScriptThread* t, void*)
	{
		Trace("[master_control] state 0x72E070 stub\n");
		if (t)
			t->DecreaseStateMessageCount();
	}

	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_control", "Node", false, true);

		//  *(inst+0x60) = 0x72BCE0 at 0x72EEB8 in native ctor 0x72EE70.
		inst->SetField60(&Proc_72BCE0);
		
		inst->AddMember(0xb66, nullptr, 0);
		inst->AddMember(0x608, nullptr, 0);
		inst->AddMember(0x7ad, nullptr, 0);
		inst->AddMember(0xdcf, nullptr, 0);
		inst->AddMember(0xdd0, nullptr, 0);
		inst->AddMember(0xb4a, nullptr, 0);
		inst->AddMember(0x6c2, nullptr, 0);
		inst->AddMember(0x6c6, nullptr, 0);
		inst->AddMember(0xcbc, nullptr, 0);
		inst->AddMember(0x8d2, nullptr, 0);
		inst->AddMember(0x5bb, nullptr, 0);
		inst->AddMember(0x640, nullptr, 0);
		inst->AddMember(0xdd1, nullptr, 0);
		inst->AddMember(0xdd2, nullptr, 0);
		inst->AddMember(0x8da, nullptr, 0);
		inst->AddMember(0x6c8, nullptr, 0);
		inst->AddMember(0xdd3, nullptr, 0);
		inst->AddMember(0xdd4, nullptr, 0);
		inst->AddMember(0x8d7, nullptr, 0);
		inst->AddMember(0x918, nullptr, 0);
		inst->AddMember(0x611, nullptr, 0);
		inst->AddMember(0xdd5, nullptr, 0);
		inst->AddMember(0xdd6, nullptr, 0);
		inst->AddMember(0x63f, nullptr, 0);
		inst->AddMember(0xdd7, nullptr, 0);
		inst->AddMember(0xdd8, (char*)"false", 0);
		inst->AddMember(0xad7, (char*)"false", 0);
		inst->AddMember(0xdd9, nullptr, 0);
		inst->AddMember(0xad8, nullptr, 0);
		inst->AddMember(0xdda, nullptr, 0);
		inst->AddMember(0xad6, (char*)"false", 0);
		inst->AddMember(0x83d, (char*)"false", 0);
		inst->AddMember(0xddb, (char*)"false", 0);
		inst->AddMember(0xddc, (char*)"false", 0);
		inst->AddMember(0xddd, (char*)"false", 0);
		inst->AddMember(0xdde, (char*)"false", 0);
		inst->AddMember(0xddf, (char*)"true", 0);
		inst->AddMember(0x917, (char*)"true", 0);
		inst->AddMember(0x914, (char*)"false", 0);
		inst->AddMember(0xbef, (char*)"false", 0);
		inst->AddMember(0xde0, (char*)"false", 0);
		inst->AddMember(0xde1, (char*)"0", 0);
		inst->AddMember(0xde2, (char*)"1", 0);
		inst->AddMember(0xde3, (char*)"0", 0);
		inst->AddMember(0xde4, nullptr, 0);
		inst->AddMember(0xde5, nullptr, 0);
		inst->AddMember(0x93f, (char*)"false", 0);
		inst->AddMember(0x945, nullptr, 0);
		inst->AddMember(0xc9c, nullptr, 0);
		inst->AddMember(0xd70, nullptr, 0);
		inst->AddMember(0xd7d, nullptr, 0);
		inst->AddMember(0xd7e, nullptr, 0);
		inst->AddMember(0xca4, nullptr, 0);
		inst->AddMember(0xd7b, nullptr, 0);
		inst->AddMember(0xd7c, nullptr, 0);
		inst->AddMember(0xca3, nullptr, 0);
		inst->AddMember(0xc93, nullptr, 0);
		inst->AddMember(0xca1, nullptr, 0);
		inst->AddMember(0xca2, nullptr, 0);
		inst->AddMember(0xc9d, nullptr, 0);
		inst->AddMember(0xca0, nullptr, 0);
		inst->AddMember(0xdc8, (char*)"false", 0);
		inst->AddMember(0xde6, (char*)"0.000000", 0);
		inst->AddMember(0xb5a, (char*)"false", 0);
		inst->AddMember(0xc5f, (char*)"true", 0);
		inst->AddMember(0xde7, nullptr, 0);
		inst->AddMember(0xde8, nullptr, 0);
		inst->AddMember(0xcb7, nullptr, 0);
		inst->AddMember(0xde9, nullptr, 0);
		inst->AddMember(0xc61, (char*)"false", 0);
		inst->AddMember(0xcc0, (char*)"false", 0);
		inst->AddMember(0xdea, (char*)"false", 0);
		//	TODO: registrations extracted from native ctor 0x72EE70
		//	(field_60 0x72BCE0 above; 37 methods and 13 locals below in
		//	native order) -- handler/state bodies still unported, stubs
		//	above preserve registration indices and dispatch shape.
		inst->AddMethod(0x125, &Proc_72C650, &State_72D7D0);
		inst->AddMethod(0x13A, &Proc_72BCE0, &State_72C580);
		inst->AddMethod(0x13C, &Proc_72BCE0, &State_72BEC0);
		inst->AddMethod(0x13D, &Proc_72BCE0, &State_72C410);
		inst->AddMethod(0x161, &Proc_72BCE0, &State_72C5A0);
		inst->AddMethod(0x183, &Proc_72C650, &State_72D5D0);
		inst->AddMethod(0x194, &Proc_72C650, &State_72D560);
		inst->AddMethod(0x1A0, &Proc_72C650, &State_72DFE0);
		inst->AddMethod(0x1D6, &Proc_72BCE0, &State_72C160);
		inst->AddMethod(0x1DA, &Proc_72BCE0, &State_72EDE0);
		inst->AddMethod(0x1E7, &Proc_72BCE0, &State_72BD60);
		inst->AddMethod(0x1EF, &Proc_72C650, &State_72D870);
		inst->AddMethod(0x21B, &Proc_72C650, &State_72D580);
		inst->AddMethod(0x24E, &Proc_72C650, &State_72DD20);
		inst->AddMethod(0x268, &Proc_72C650, &State_72E020);
		inst->AddMethod(0x28F, &Proc_72C650, &State_72D4D0);
		inst->AddMethod(0x290, &Proc_72C650, &State_72D910);
		inst->AddMethod(0x2BE, &Proc_72BCE0, &State_72C250);
		inst->AddMethod(0x304, &Proc_72C650, &State_72EE10);
		inst->AddMethod(0x3A1, &Proc_72C650, &State_72D690);
		inst->AddMethod(0x3A4, &Proc_72C650, &State_72D5F0);
		inst->AddMethod(0x3D0, &Proc_72C650, &State_72DBE0);
		inst->AddMethod(0x3E1, &Proc_72C650, &State_72DB30);
		inst->AddMethod(0x40A, &Proc_72C650, &State_72D540);
		inst->AddMethod(0x444, &Proc_72BCE0, &State_72BD70);
		inst->AddMethod(0x445, &Proc_72BCE0, &State_72BDE0);
		inst->AddMethod(0x446, &Proc_72BCE0, &State_72BE50);
		inst->AddMethod(0x447, &Proc_72BCE0, &State_72C100);
		inst->AddMethod(0x448, &Proc_72BCE0, &State_72C630);
		inst->AddMethod(0x449, &Proc_72C650, &State_72D500);
		inst->AddMethod(0x44A, &Proc_72C650, &State_72D520);
		inst->AddMethod(0x44B, &Proc_72C650, &State_72EE40);
		inst->AddMethod(0x44C, &Proc_72C650, &State_72D730);
		inst->AddMethod(0x44D, &Proc_72C650, &State_72D9E0);
		inst->AddMethod(0x44E, &Proc_72C650, &State_72DA90);
		inst->AddMethod(0x44F, &Proc_72C650, &State_72DC80);
		inst->AddMethod(0x450, &Proc_72C650, &State_72E070);

		inst->AddLocal(&Proc_72BCE0, tTRUTH);
		inst->AddLocal(&Proc_72BCE0, tEntity);
		inst->AddLocal(&Proc_72BCE0, tINTEGER);
		inst->AddLocal(&Proc_72BCE0, tINTEGER);
		inst->AddLocal(&Proc_72BCE0, tINTEGER);
		inst->AddLocal(&Proc_72C650, tTRUTH);
		inst->AddLocal(&Proc_72C650, tNUMBER);
		inst->AddLocal(&Proc_72C650, tNUMBER);
		inst->AddLocal(&Proc_72C650, tTRUTH);
		inst->AddLocal(&Proc_72C650, tINTEGER);
		inst->AddLocal(&Proc_72C650, tINTEGER);
		inst->AddLocal(&Proc_72C650, (DataType*)GlobalScriptsArray[56]);
		inst->AddLocal(&Proc_72C650, (DataType*)GlobalScriptsArray[68]);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control::Create();