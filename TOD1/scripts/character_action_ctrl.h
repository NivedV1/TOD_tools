class character_action_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_action_ctrl", "Node", false, false);
		
		inst->AddMember(0x1516, nullptr, 0);
		inst->AddMember(0xbce, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x126c, (char*)"false", 0);
		inst->AddMember(0x126d, nullptr, 0);
		inst->AddMember(0x15d7, nullptr, 0);
		inst->AddMember(0x126b, nullptr, 0);
		inst->AddMember(0x1154, nullptr, 0);
		inst->AddMember(0x169b, nullptr, 0);
		inst->AddMember(0x169c, nullptr, 0);
		inst->AddMember(0x16b5, nullptr, 0);
		inst->AddMember(0x550, nullptr, 0);
		inst->AddMember(0x551, nullptr, 0);
		inst->AddMember(0x16b6, nullptr, 0);
		inst->AddMember(0x16b7, nullptr, 0);
		inst->AddMember(0x16b8, nullptr, 0);
		inst->AddMember(0x16b9, nullptr, 0);
		inst->AddMember(0x16ba, nullptr, 0);
		inst->AddMember(0x16bb, nullptr, 0);
		inst->AddMember(0x16bc, nullptr, 0);
		inst->AddMember(0x115c, nullptr, 0);
		inst->AddMember(0x16bd, (char*)"false", 0);
		inst->AddMember(0x16be, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0x1515, nullptr, 0);
		inst->AddMember(0x1514, nullptr, 0);
		inst->AddMember(0xaef, nullptr, 0);
		inst->AddMember(0xaf1, nullptr, 0);
		inst->AddMember(0x1236, (char*)"0.000000", 0);
		inst->AddMember(0x16bf, nullptr, 0);
		inst->AddMember(0x16c0, nullptr, 0);
		inst->AddMember(0x16c1, nullptr, 0);
		inst->AddMember(0x16c2, (char*)"false", 0);
		inst->AddMember(0x15fb, nullptr, 0);
		//	TODO: unported 87 method handler(s) and 37 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_action_ctrl::Create();