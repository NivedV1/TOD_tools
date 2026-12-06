class character_Combat_Move_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_Combat_Move_ctrl", "Node", false, false);
		
		inst->AddMember(0x151e, (char*)"2", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0xbd0, (char*)"110.000000", 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x1557, nullptr, 0);
		inst->AddMember(0x690, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x1533, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x1672, nullptr, 0);
		inst->AddMember(0x14f6, nullptr, 0);
		inst->AddMember(0x1673, nullptr, 0);
		inst->AddMember(0x1674, nullptr, 0);
		inst->AddMember(0x107, (char*)"false", 0);
		inst->AddMember(0x1675, nullptr, 0);
		inst->AddMember(0x1676, nullptr, 0);
		inst->AddMember(0x1677, nullptr, 0);
		inst->AddMember(0x1517, nullptr, 0);
		inst->AddMember(0x1678, (char*)"0", 0);
		inst->AddMember(0x1679, nullptr, 0);
		inst->AddMember(0x167a, (char*)"false", 0);
		inst->AddMember(0x167b, nullptr, 0);
		inst->AddMember(0x167c, nullptr, 0);
		inst->AddMember(0x167d, nullptr, 0);
		inst->AddMember(0x14f8, nullptr, 0);
		inst->AddMember(0x167e, nullptr, 0);
		inst->AddMember(0x167f, nullptr, 0);
		inst->AddMember(0x14f9, nullptr, 0);
		inst->AddMember(0x1680, (char*)"0.000000", 0);
		inst->AddMember(0x1681, nullptr, 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0x1682, nullptr, 0);
		inst->AddMember(0x1683, nullptr, 0);
		inst->AddMember(0x1684, nullptr, 0);
		//	TODO: unported 51 method handler(s) and 148 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Combat_Move_ctrl::Create();