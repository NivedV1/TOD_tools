class master_control : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control", "Node", false, false);
		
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
		//	TODO: unported 37 method handler(s) and 13 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control::Create();