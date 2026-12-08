class character_root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_root", "NodeSpatial", false, false);
		
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, (char*)"6", 0);
		inst->AddMember(0x2a8, nullptr, 0);
		inst->AddMember(0x15c4, (char*)"false", 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0xad9, nullptr, 0);
		inst->AddMember(0x638, (char*)"0", 0);
		inst->AddMember(0x15c5, (char*)"true", 0);
		inst->AddMember(0x154f, nullptr, 0);
		inst->AddMember(0x62a, (char*)"1", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		inst->AddMember(0x15c6, (char*)"0.000000", 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x6c1, nullptr, 0);
		inst->AddMember(0x69f, nullptr, 0);
		inst->AddMember(0x62c, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0xa27, nullptr, 0);
		inst->AddMember(0x623, nullptr, 0);
		inst->AddMember(0xad5, nullptr, 0);
		inst->AddMember(0x698, nullptr, 0);
		inst->AddMember(0x6be, nullptr, 0);
		inst->AddMember(0x62d, nullptr, 0);
		inst->AddMember(0x7ad, nullptr, 0);
		inst->AddMember(0x9e2, nullptr, 0);
		inst->AddMember(0xadb, nullptr, 0);
		inst->AddMember(0x1306, nullptr, 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x6ac, nullptr, 0);
		inst->AddMember(0x8d2, nullptr, 0);
		inst->AddMember(0xad4, nullptr, 0);
		inst->AddMember(0x15c7, nullptr, 0);
		inst->AddMember(0x15c8, nullptr, 0);
		inst->AddMember(0x6b7, nullptr, 0);
		inst->AddMember(0x75c, nullptr, 0);
		inst->AddMember(0xd50, nullptr, 0);
		inst->AddMember(0x15c9, nullptr, 0);
		inst->AddMember(0x2c2, nullptr, 0);
		inst->AddMember(0x15ca, (char*)"100.000000", 0);
		inst->AddMember(0x779, nullptr, 0);
		inst->AddMember(0xae7, nullptr, 0);
		inst->AddMember(0x15cb, nullptr, 0);
		inst->AddMember(0xa3d, (char*)"-1", 0);
		inst->AddMember(0x639, nullptr, 0);
		inst->AddMember(0x15cc, (char*)"false", 0);
		inst->AddMember(0x15cd, nullptr, 0);
		inst->AddMember(0xa3c, nullptr, 0);
		inst->AddMember(0xa70, nullptr, 0);
		inst->AddMember(0x15ce, (char*)"0", 0);
		inst->AddMember(0x15cf, nullptr, 0);
		inst->AddMember(0x15d0, nullptr, 0);
		inst->AddMember(0x15d1, nullptr, 0);
		inst->AddMember(0x15d2, (char*)"true", 0);
		inst->AddMember(0x15d3, nullptr, 0);
		inst->AddMember(0xada, (char*)"0.000000", 0);
		inst->AddMember(0x154a, (char*)"0.000000", 0);
		inst->AddMember(0xf6, (char*)"true", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x15d4, (char*)"false", 0);
		inst->AddMember(0x15d5, (char*)"0", 0);
		//	TODO: unported 23 method handler(s) and 18 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_root::Create();