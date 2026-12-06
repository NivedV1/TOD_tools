class character_combat_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_combat_ctrl", "Node", false, false);
		
		inst->AddMember(0xbd1, nullptr, 0);
		inst->AddMember(0x1120, nullptr, 0);
		inst->AddMember(0xc7d, nullptr, 0);
		inst->AddMember(0x1686, nullptr, 0);
		inst->AddMember(0x1687, nullptr, 0);
		inst->AddMember(0x1688, nullptr, 0);
		inst->AddMember(0x15c1, nullptr, 0);
		inst->AddMember(0x15c2, nullptr, 0);
		inst->AddMember(0x151c, (char*)"25.000000", 0);
		inst->AddMember(0x1689, (char*)"false", 0);
		inst->AddMember(0x88b, nullptr, 0);
		inst->AddMember(0x15ff, (char*)"true", 0);
		inst->AddMember(0x168a, (char*)"false", 0);
		inst->AddMember(0x168b, (char*)"true", 0);
		inst->AddMember(0xa7a, nullptr, 0);
		inst->AddMember(0xd54, (char*)"false", 0);
		inst->AddMember(0x168c, (char*)"false", 0);
		inst->AddMember(0x168d, (char*)"0.500000", 0);
		inst->AddMember(0x168e, (char*)"true", 0);
		inst->AddMember(0xd52, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x1533, nullptr, 0);
		inst->AddMember(0x168f, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x164c, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		//	TODO: unported 43 method handler(s) and 20 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_combat_ctrl::Create();