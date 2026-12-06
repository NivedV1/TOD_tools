class master_control_load_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_load_ctrl", "Node", false, false);
		
		inst->AddMember(0xcee, nullptr, 0);
		inst->AddMember(0xcef, nullptr, 0);
		inst->AddMember(0xcf0, nullptr, 0);
		inst->AddMember(0xcf1, nullptr, 0);
		inst->AddMember(0xcf2, nullptr, 0);
		inst->AddMember(0xcf3, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0xcf4, nullptr, 0);
		inst->AddMember(0xcf5, nullptr, 0);
		inst->AddMember(0xcf6, nullptr, 0);
		inst->AddMember(0xc0c, nullptr, 0);
		inst->AddMember(0xcf7, nullptr, 0);
		inst->AddMember(0xcf8, nullptr, 0);
		inst->AddMember(0xcf9, nullptr, 0);
		inst->AddMember(0xcfa, nullptr, 0);
		inst->AddMember(0xcfb, nullptr, 0);
		inst->AddMember(0xcfc, (char*)"false", 0);
		inst->AddMember(0xb3c, nullptr, 0);
		inst->AddMember(0x9a7, nullptr, 0);
		inst->AddMember(0xcfd, nullptr, 0);
		inst->AddMember(0xcfe, nullptr, 0);
		inst->AddMember(0xcff, nullptr, 0);
		inst->AddMember(0xd00, nullptr, 0);
		inst->AddMember(0xd01, nullptr, 0);
		inst->AddMember(0xd02, nullptr, 0);
		inst->AddMember(0xc08, nullptr, 0);
		inst->AddMember(0xc09, nullptr, 0);
		inst->AddMember(0xc0b, nullptr, 0);
		inst->AddMember(0xb37, nullptr, 0);
		inst->AddMember(0xb38, nullptr, 0);
		inst->AddMember(0x902, (char*)"false", 0);
		inst->AddMember(0x8fd, nullptr, 0);
		inst->AddMember(0x8fe, nullptr, 0);
		inst->AddMember(0x8ff, nullptr, 0);
		inst->AddMember(0x900, nullptr, 0);
		inst->AddMember(0x901, nullptr, 0);
		inst->AddMember(0xd03, nullptr, 0);
		inst->AddMember(0xd04, (char*)"false", 0);
		//	TODO: unported 14 method handler(s) and 33 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_load_ctrl::Create();