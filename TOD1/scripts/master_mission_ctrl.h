class master_mission_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_mission_ctrl", "Node", false, false);
		
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0xb1e, nullptr, 0);
		inst->AddMember(0xb1f, nullptr, 0);
		inst->AddMember(0xb20, nullptr, 0);
		inst->AddMember(0x7d1, nullptr, 0);
		inst->AddMember(0xb21, (char*)"0.000000", 0);
		inst->AddMember(0xb22, (char*)"0", 0);
		inst->AddMember(0xb23, (char*)"0", 0);
		inst->AddMember(0xb24, (char*)"0", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0x8d5, nullptr, 0);
		inst->AddMember(0x803, (char*)"-1", 0);
		inst->AddMember(0x86e, (char*)"-1", 0);
		inst->AddMember(0xb25, (char*)"-1", 0);
		inst->AddMember(0xb26, nullptr, 0);
		inst->AddMember(0xb27, nullptr, 0);
		inst->AddMember(0xb28, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0xb29, nullptr, 0);
		inst->AddMember(0xb2a, (char*)"false", 0);
		inst->AddMember(0x7fe, nullptr, 0);
		inst->AddMember(0xb2b, (char*)"0", 0);
		inst->AddMember(0xb2c, (char*)"false", 0);
		inst->AddMember(0xb2d, nullptr, 0);
		inst->AddMember(0xb2e, nullptr, 0);
		inst->AddMember(0xb2f, nullptr, 0);
		inst->AddMember(0xb30, (char*)"false", 0);
		inst->AddMember(0x873, (char*)"false", 0);
		inst->AddMember(0xb31, nullptr, 0);
		inst->AddMember(0x912, nullptr, 0);
		inst->AddMember(0xb32, nullptr, 0);
		inst->AddMember(0x872, nullptr, 0);
		inst->AddMember(0xb33, (char*)"false", 0);
		inst->AddMember(0xb34, nullptr, 0);
		inst->AddMember(0xb35, nullptr, 0);
		inst->AddMember(0xb36, nullptr, 0);
		inst->AddMember(0xb37, nullptr, 0);
		inst->AddMember(0xb38, nullptr, 0);
		inst->AddMember(0xb39, nullptr, 0);
		inst->AddMember(0xb3a, nullptr, 0);
		inst->AddMember(0xb3b, (char*)"false", 0);
		inst->AddMember(0xb3c, nullptr, 0);
		inst->AddMember(0x6c4, nullptr, 0);
		//	TODO: unported 26 method handler(s) and 33 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_mission_ctrl::Create();