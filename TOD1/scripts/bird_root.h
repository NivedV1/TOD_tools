class bird_root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("bird_root", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"16", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x2a8, (char*)"7", 0);
		inst->AddMember(0x9e2, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x618, nullptr, 0);
		inst->AddMember(0x62a, (char*)"8", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		inst->AddMember(0x15c6, (char*)"0.000000", 0);
		inst->AddMember(0x639, nullptr, 0);
		//	TODO: unported 11 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

bird_root::Create();