class database_weapon_type : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_weapon_type", "Node", false, false);
		
		inst->AddMember(0x1252, nullptr, 0);
		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0x78, (char*)"0.000000", 0);
		inst->AddMember(0x1134, (char*)"1", 0);
		inst->AddMember(0xa76, (char*)"0", 0);
		inst->AddMember(0x114c, (char*)"0.000000", 0);
		inst->AddMember(0x114d, (char*)"0.000000", 0);
		inst->AddMember(0x114e, (char*)"0.000000", 0);
		inst->AddMember(0x115b, (char*)"0.000000", 0);
		inst->AddMember(0x1236, (char*)"0.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x1152, (char*)"0.000000", 0);
		inst->AddMember(0x111f, (char*)"0.000000", 0);
		inst->AddMember(0x1153, (char*)"0.000000", 0);
		inst->AddMember(0xf5d, (char*)"0.000000", 0);
		inst->AddMember(0xc7c, (char*)"0.000000", 0);
		inst->AddMember(0xa2c, (char*)"0.000000", 0);
		inst->AddMember(0x1dd, (char*)"0.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x1253, (char*)"0.000000", 0);
		inst->AddMember(0x1254, (char*)"0.000000", 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0x1255, nullptr, 0);
		inst->AddMember(0x1256, (char*)"0.000000", 0);
		inst->AddMember(0x1257, (char*)"0.040000", 0);
		inst->AddMember(0x112c, nullptr, 0);
		inst->AddMember(0x1258, nullptr, 0);
		inst->AddMember(0x1130, nullptr, 0);
		inst->AddMember(0x1259, nullptr, 0);
		inst->AddMember(0x125a, nullptr, 0);
		inst->AddMember(0x1238, (char*)"0.000000", 0);
		inst->AddMember(0xa3, nullptr, 0);
		inst->AddMember(0x1242, (char*)"0", 0);
		inst->AddMember(0x1355, (char*)"0", 0);
		inst->AddMember(0xab, nullptr, 0);
		inst->AddMember(0xaee, (char*)"0.000000", 0);
		inst->AddMember(0xaf0, (char*)"0.000000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_weapon_type::Create();