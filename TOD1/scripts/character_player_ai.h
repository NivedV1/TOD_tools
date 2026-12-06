class character_player_ai : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_player_ai", "Node", false, false);
		
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x619, nullptr, 0);
		inst->AddMember(0x618, nullptr, 0);
		inst->AddMember(0x610, nullptr, 0);
		inst->AddMember(0x151d, nullptr, 0);
		inst->AddMember(0x1582, nullptr, 0);
		inst->AddMember(0x1583, (char*)"75.000000", 0);
		inst->AddMember(0xa2b, (char*)"0.000000", 0);
		inst->AddMember(0x107b, (char*)"1000.000000", 0);
		inst->AddMember(0x107a, (char*)"0.000000", 0);
		inst->AddMember(0x15e5, nullptr, 0);
		inst->AddMember(0x15e6, nullptr, 0);
		inst->AddMember(0x151c, nullptr, 0);
		inst->AddMember(0x1442, nullptr, 0);
		inst->AddMember(0xdec, nullptr, 0);
		inst->AddMember(0x675, (char*)"true", 0);
		inst->AddMember(0x15e7, (char*)"true", 0);
		inst->AddMember(0xd3f, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x15e8, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0xd52, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x15e9, (char*)"false", 0);
		inst->AddMember(0x64a, nullptr, 0);
		inst->AddMember(0x64b, nullptr, 0);
		inst->AddMember(0x64c, nullptr, 0);
		inst->AddMember(0x64d, nullptr, 0);
		inst->AddMember(0x64e, nullptr, 0);
		inst->AddMember(0x64f, nullptr, 0);
		inst->AddMember(0x650, nullptr, 0);
		inst->AddMember(0x285, (char*)"20", 0);
		inst->AddMember(0x1443, (char*)"0", 0);
		inst->AddMember(0x15ea, nullptr, 0);
		inst->AddMember(0xca5, nullptr, 0);
		inst->AddMember(0x15eb, nullptr, 0);
		inst->AddMember(0x15ec, nullptr, 0);
		inst->AddMember(0x15ed, (char*)"false", 0);
		inst->AddMember(0x15a5, nullptr, 0);
		inst->AddMember(0x15ee, nullptr, 0);
		inst->AddMember(0x15ef, (char*)"0", 0);
		inst->AddMember(0x15f0, nullptr, 0);
		inst->AddMember(0x15f1, nullptr, 0);
		inst->AddMember(0x2a4, (char*)"1.000000", 0);
		inst->AddMember(0x2a6, (char*)"1", 0);
		inst->AddMember(0x2a7, (char*)"0", 0);
		inst->AddMember(0x1519, (char*)"1", 0);
		inst->AddMember(0x15f2, (char*)"false", 0);
		inst->AddMember(0x83c, (char*)"false", 0);
		inst->AddMember(0x1293, (char*)"false", 0);
		inst->AddMember(0x145b, (char*)"true", 0);
		inst->AddMember(0xa7b, nullptr, 0);
		inst->AddMember(0x15e2, nullptr, 0);
		inst->AddMember(0x15e3, nullptr, 0);
		inst->AddMember(0x7a8, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x690, nullptr, 0);
		inst->AddMember(0x15f3, nullptr, 0);
		inst->AddMember(0x15f4, nullptr, 0);
		inst->AddMember(0x1557, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x1533, nullptr, 0);
		inst->AddMember(0x1540, nullptr, 0);
		inst->AddMember(0x15f5, nullptr, 0);
		inst->AddMember(0x15f6, nullptr, 0);
		inst->AddMember(0xa7a, nullptr, 0);
		inst->AddMember(0x154e, (char*)"0.000000", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//	TODO: unported 92 method handler(s) and 76 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_player_ai::Create();