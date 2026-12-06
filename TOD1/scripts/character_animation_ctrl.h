class character_animation_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_animation_ctrl", "Node", false, false);
		
		inst->AddMember(0x169d, (char*)"PlayerAnims", 0);
		inst->AddMember(0x6fa, (char*)"1", 0);
		inst->AddMember(0x169e, nullptr, 0);
		inst->AddMember(0x169f, nullptr, 0);
		inst->AddMember(0x16a0, nullptr, 0);
		inst->AddMember(0x153f, nullptr, 0);
		inst->AddMember(0x61e, nullptr, 0);
		inst->AddMember(0x15c3, (char*)"0", 0);
		inst->AddMember(0xd56, nullptr, 0);
		inst->AddMember(0x1564, nullptr, 0);
		inst->AddMember(0x797, nullptr, 0);
		inst->AddMember(0xd4d, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0xd4f, (char*)"0.000000", 0);
		inst->AddMember(0xd4e, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x16a1, nullptr, 0);
		inst->AddMember(0x696, nullptr, 0);
		inst->AddMember(0x16a2, (char*)"false", 0);
		inst->AddMember(0x1600, (char*)"true", 0);
		inst->AddMember(0x1551, nullptr, 0);
		inst->AddMember(0x1550, nullptr, 0);
		inst->AddMember(0x1568, nullptr, 0);
		inst->AddMember(0x1569, nullptr, 0);
		inst->AddMember(0x14c6, nullptr, 0);
		inst->AddMember(0x1543, nullptr, 0);
		inst->AddMember(0x1545, nullptr, 0);
		inst->AddMember(0x154d, (char*)"false", 0);
		inst->AddMember(0x1518, nullptr, 0);
		inst->AddMember(0x15b8, nullptr, 0);
		inst->AddMember(0x15b9, (char*)"false", 0);
		inst->AddMember(0x15ba, nullptr, 0);
		inst->AddMember(0x15bb, nullptr, 0);
		inst->AddMember(0x15e1, (char*)"false", 0);
		inst->AddMember(0x14f5, (char*)"false", 0);
		inst->AddMember(0x16a3, (char*)"false", 0);
		inst->AddMember(0x16a4, (char*)"false", 0);
		inst->AddMember(0xd55, (char*)"false", 0);
		inst->AddMember(0x16a5, (char*)"false", 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x690, nullptr, 0);
		inst->AddMember(0xd53, nullptr, 0);
		inst->AddMember(0x1647, (char*)"false", 0);
		inst->AddMember(0x156b, nullptr, 0);
		inst->AddMember(0x8bc, (char*)"false", 0);
		inst->AddMember(0x156c, (char*)"false", 0);
		inst->AddMember(0x15fe, (char*)"true", 0);
		inst->AddMember(0x15bc, (char*)"false", 0);
		inst->AddMember(0x151b, (char*)"false", 0);
		inst->AddMember(0x16a6, nullptr, 0);
		//	TODO: unported 114 method handler(s) and 24 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_animation_ctrl::Create();