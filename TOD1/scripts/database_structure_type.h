class database_structure_type : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_structure_type", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x191, (char*)"30.000000", 0);
		inst->AddMember(0x619, (char*)"8.000000", 0);
		inst->AddMember(0x94b, (char*)"5.000000", 0);
		inst->AddMember(0x94c, (char*)"100.000000", 0);
		inst->AddMember(0x131e, (char*)"0.000000", 0);
		inst->AddMember(0x131f, (char*)"5000.000000", 0);
		inst->AddMember(0x1320, (char*)"0.000000", 0);
		inst->AddMember(0x12e4, (char*)"0.700000", 0);
		inst->AddMember(0x131c, (char*)"50.000000", 0);
		inst->AddMember(0x12e5, (char*)"1.000000", 0);
		inst->AddMember(0x12e7, (char*)"8.000000", 0);
		inst->AddMember(0x12dc, (char*)"true", 0);
		inst->AddMember(0xab9, (char*)"true", 0);
		inst->AddMember(0xaba, (char*)"true", 0);
		inst->AddMember(0x130e, (char*)"true", 0);
		inst->AddMember(0x12ef, (char*)"false", 0);
		inst->AddMember(0x1300, (char*)"false", 0);
		inst->AddMember(0x130f, (char*)"false", 0);
		inst->AddMember(0x12eb, (char*)"false", 0);
		inst->AddMember(0x1303, (char*)"false", 0);
		inst->AddMember(0x1305, (char*)"false", 0);
		inst->AddMember(0x12fc, (char*)"true", 0);
		inst->AddMember(0x12fd, (char*)"true", 0);
		inst->AddMember(0x12fe, (char*)"true", 0);
		inst->AddMember(0x1304, (char*)"false", 0);
		inst->AddMember(0xabb, (char*)"0.040000", 0);
		inst->AddMember(0xabc, (char*)"0.150000", 0);
		inst->AddMember(0x12ed, (char*)"1.000000", 0);
		inst->AddMember(0x1324, (char*)"1.000000", 0);
		inst->AddMember(0x1325, (char*)"1.000000", 0);
		inst->AddMember(0x1326, (char*)"1.000000", 0);
		inst->AddMember(0x169, (char*)"0.800000", 0);
		inst->AddMember(0x16a, (char*)"0.800000", 0);
		inst->AddMember(0x1323, (char*)"0.800000", 0);
		inst->AddMember(0x1327, (char*)"0.500000", 0);
		inst->AddMember(0x1329, (char*)"0.000000", 0);
		inst->AddMember(0x1328, (char*)"true", 0);
		inst->AddMember(0x132a, (char*)"false", 0);
		inst->AddMember(0x6a6, (char*)"0", 0);
		inst->AddMember(0xb1b, (char*)"0.200000", 0);
		inst->AddMember(0x132b, (char*)"0.000000 0.000000 1.000000", 0);
		inst->AddMember(0x132c, (char*)"0.000000 1.500000 0.000000", 0);
		inst->AddMember(0x1242, (char*)"0", 0);
		inst->AddMember(0x1355, (char*)"0", 0);
		inst->AddMember(0x1349, (char*)"0", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_structure_type::Create();