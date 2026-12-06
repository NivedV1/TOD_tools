class character_Normal_Move_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_Normal_Move_ctrl", "Node", false, false);
		
		inst->AddMember(0x151e, (char*)"0", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0x1648, (char*)"false", 0);
		inst->AddMember(0x1649, (char*)"false", 0);
		inst->AddMember(0x164a, (char*)"false", 0);
		inst->AddMember(0x164b, (char*)"0", 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x1557, nullptr, 0);
		inst->AddMember(0x164c, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x164d, nullptr, 0);
		inst->AddMember(0x164e, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x164f, (char*)"false", 0);
		inst->AddMember(0x1650, (char*)"false", 0);
		inst->AddMember(0x1651, nullptr, 0);
		inst->AddMember(0x1652, (char*)"false", 0);
		inst->AddMember(0x1653, nullptr, 0);
		inst->AddMember(0x1654, nullptr, 0);
		inst->AddMember(0x13cb, (char*)"70.000000", 0);
		inst->AddMember(0x13cc, (char*)"25.000000", 0);
		inst->AddMember(0x13cd, (char*)"45.000000", 0);
		inst->AddMember(0x1655, nullptr, 0);
		inst->AddMember(0x1656, nullptr, 0);
		inst->AddMember(0x1657, nullptr, 0);
		inst->AddMember(0x1658, nullptr, 0);
		inst->AddMember(0x1659, (char*)"false", 0);
		//	TODO: unported 99 method handler(s) and 118 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Normal_Move_ctrl::Create();