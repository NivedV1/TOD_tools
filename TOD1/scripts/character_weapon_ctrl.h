class character_weapon_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_weapon_ctrl", "Node", false, false);
		
		inst->AddMember(0x14fa, (char*)"false", 0);
		inst->AddMember(0x1157, nullptr, 0);
		inst->AddMember(0x875, nullptr, 0);
		inst->AddMember(0x14fb, nullptr, 0);
		inst->AddMember(0x14fc, nullptr, 0);
		inst->AddMember(0x6bf, nullptr, 0);
		inst->AddMember(0xae9, nullptr, 0);
		inst->AddMember(0x877, nullptr, 0);
		inst->AddMember(0x1158, nullptr, 0);
		inst->AddMember(0x14fd, nullptr, 0);
		inst->AddMember(0x14fe, nullptr, 0);
		inst->AddMember(0x14ff, nullptr, 0);
		inst->AddMember(0xaec, nullptr, 0);
		inst->AddMember(0x1155, nullptr, 0);
		inst->AddMember(0x1500, nullptr, 0);
		inst->AddMember(0x1501, nullptr, 0);
		inst->AddMember(0x1502, nullptr, 0);
		inst->AddMember(0x1503, nullptr, 0);
		inst->AddMember(0x1504, nullptr, 0);
		inst->AddMember(0x1505, nullptr, 0);
		inst->AddMember(0x1506, nullptr, 0);
		inst->AddMember(0x1507, nullptr, 0);
		inst->AddMember(0x1508, nullptr, 0);
		inst->AddMember(0x1509, nullptr, 0);
		inst->AddMember(0x115d, nullptr, 0);
		inst->AddMember(0x150a, nullptr, 0);
		inst->AddMember(0x10f3, nullptr, 0);
		inst->AddMember(0x150b, nullptr, 0);
		inst->AddMember(0x150c, nullptr, 0);
		inst->AddMember(0x150d, nullptr, 0);
		inst->AddMember(0x150e, nullptr, 0);
		inst->AddMember(0x150f, nullptr, 0);
		inst->AddMember(0x1510, nullptr, 0);
		inst->AddMember(0x1511, nullptr, 0);
		inst->AddMember(0x1512, (char*)"false", 0);
		inst->AddMember(0x1513, nullptr, 0);
		//	TODO: unported 67 method handler(s) and 55 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_weapon_ctrl::Create();