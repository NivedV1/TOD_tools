class database_mounted_weapon_type : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_mounted_weapon_type", "Node", false, false);
		
		inst->AddMember(0xbcd, nullptr, 0);
		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0x78, (char*)"0.000000", 0);
		inst->AddMember(0x1134, (char*)"1", 0);
		inst->AddMember(0x114c, (char*)"0.000000", 0);
		inst->AddMember(0x619, (char*)"2000.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x1d9, nullptr, 0);
		inst->AddMember(0x1152, (char*)"0.000000", 0);
		inst->AddMember(0x111f, (char*)"0.000000", 0);
		inst->AddMember(0x1153, (char*)"0.000000", 0);
		inst->AddMember(0xf5d, (char*)"0.000000", 0);
		inst->AddMember(0xc7c, (char*)"0.000000", 0);
		inst->AddMember(0xa2c, (char*)"0.000000", 0);
		inst->AddMember(0x1dd, (char*)"0.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x1256, (char*)"0.000000", 0);
		inst->AddMember(0x1257, (char*)"0.040000", 0);
		inst->AddMember(0x112c, nullptr, 0);
		inst->AddMember(0x1258, nullptr, 0);
		inst->AddMember(0x1130, nullptr, 0);
		inst->AddMember(0x1259, nullptr, 0);
		inst->AddMember(0x125a, nullptr, 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0xd57, (char*)"0.750000", 0);
		inst->AddMember(0xd58, (char*)"2.500000", 0);
		inst->AddMember(0xd59, (char*)"1.500000", 0);
		inst->AddMember(0x143f, (char*)"10.000000", 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_mounted_weapon_type::Create();