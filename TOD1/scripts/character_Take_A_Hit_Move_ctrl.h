class character_Take_A_Hit_Move_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_Take_A_Hit_Move_ctrl", "Node", false, false);
		
		inst->AddMember(0x151e, (char*)"1", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x1533, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x1534, nullptr, 0);
		inst->AddMember(0x1535, (char*)"0", 0);
		inst->AddMember(0x1536, nullptr, 0);
		inst->AddMember(0x1537, (char*)"0.000000", 0);
		inst->AddMember(0x1538, (char*)"0", 0);
		inst->AddMember(0x1539, nullptr, 0);
		inst->AddMember(0x153a, (char*)"false", 0);
		inst->AddMember(0x153b, nullptr, 0);
		inst->AddMember(0x153c, nullptr, 0);
		inst->AddMember(0x153d, (char*)"false", 0);
		inst->AddMember(0x153e, (char*)"0", 0);
		//	TODO: unported 37 method handler(s) and 76 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Take_A_Hit_Move_ctrl::Create();