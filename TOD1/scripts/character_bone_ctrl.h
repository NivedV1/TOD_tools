class character_bone_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_bone_ctrl", "Node", false, false);
		
		inst->AddMember(0x1691, (char*)"true", 0);
		inst->AddMember(0xa28, nullptr, 0);
		inst->AddMember(0x1692, nullptr, 0);
		inst->AddMember(0x15fa, nullptr, 0);
		inst->AddMember(0x1693, nullptr, 0);
		inst->AddMember(0x1694, nullptr, 0);
		inst->AddMember(0x1695, nullptr, 0);
		inst->AddMember(0x1696, nullptr, 0);
		inst->AddMember(0x1697, nullptr, 0);
		inst->AddMember(0x1698, nullptr, 0);
		inst->AddMember(0x1690, (char*)"false", 0);
		inst->AddMember(0xa2a, nullptr, 0);
		inst->AddMember(0x1625, nullptr, 0);
		inst->AddMember(0xd4d, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x1699, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x78, (char*)"5.000000", 0);
		inst->AddMember(0x169a, (char*)"15.000000", 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0xf6, nullptr, 0);
		//	TODO: unported 12 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_bone_ctrl::Create();