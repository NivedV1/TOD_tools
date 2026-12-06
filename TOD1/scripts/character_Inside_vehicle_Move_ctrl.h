class character_Inside_vehicle_Move_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_Inside_vehicle_Move_ctrl", "Node", false, false);
		
		inst->AddMember(0x151e, (char*)"4", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0x2b5, (char*)"0", 0);
		inst->AddMember(0x610, nullptr, 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x1662, (char*)"false", 0);
		inst->AddMember(0x1663, (char*)"false", 0);
		inst->AddMember(0x1664, nullptr, 0);
		inst->AddMember(0x1665, nullptr, 0);
		inst->AddMember(0x1666, nullptr, 0);
		inst->AddMember(0x1667, nullptr, 0);
		inst->AddMember(0x61f, (char*)"false", 0);
		//	TODO: unported 33 method handler(s) and 119 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Inside_vehicle_Move_ctrl::Create();