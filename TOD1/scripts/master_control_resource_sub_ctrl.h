class master_control_resource_sub_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_resource_sub_ctrl", "Node", false, false);
		
		inst->AddMember(0xc63, (char*)"25.000000", 0);
		inst->AddMember(0xc64, (char*)"10.000000", 0);
		inst->AddMember(0xc65, (char*)"0.000000", 0);
		inst->AddMember(0xc66, (char*)"70.000000", 0);
		inst->AddMember(0x90b, (char*)"5", 0);
		inst->AddMember(0xc67, (char*)"1", 0);
		inst->AddMember(0xc68, (char*)"0.500000", 0);
		inst->AddMember(0xc69, (char*)"0.100000", 0);
		inst->AddMember(0xc6a, (char*)"false", 0);
		inst->AddMember(0xc6b, (char*)"25.000000", 0);
		inst->AddMember(0xc6c, (char*)"false", 0);
		inst->AddMember(0xc6d, (char*)"false", 0);
		inst->AddMember(0xc6e, (char*)"false", 0);
		inst->AddMember(0xc6f, (char*)"false", 0);
		inst->AddMember(0xc70, (char*)"false", 0);
		inst->AddMember(0xc71, (char*)"false", 0);
		inst->AddMember(0xc72, nullptr, 0);
		inst->AddMember(0xc73, nullptr, 0);
		inst->AddMember(0xc74, nullptr, 0);
		inst->AddMember(0xc75, (char*)"true", 0);
		inst->AddMember(0xc76, (char*)"true", 0);
		inst->AddMember(0xc77, nullptr, 0);
		inst->AddMember(0xc78, nullptr, 0);
		inst->AddMember(0xc79, nullptr, 0);
		inst->AddMember(0x940, (char*)"false", 0);
		inst->AddMember(0xc7a, (char*)"0", 0);
		inst->AddMember(0xc7b, (char*)"false", 0);
		//	TODO: unported 11 method handler(s) and 14 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_resource_sub_ctrl::Create();