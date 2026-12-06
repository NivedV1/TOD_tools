class Destroyable_Object : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Destroyable_Object", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"6", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x1301, nullptr, 0);
		inst->AddMember(0x1302, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x1306, nullptr, 0);
		inst->AddMember(0x1307, nullptr, 0);
		inst->AddMember(0x62a, (char*)"2", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		inst->AddMember(0x1308, nullptr, 0);
		inst->AddMember(0x62d, nullptr, 0);
		inst->AddMember(0x1309, nullptr, 0);
		inst->AddMember(0x130a, nullptr, 0);
		inst->AddMember(0x130b, nullptr, 0);
		inst->AddMember(0x130c, nullptr, 0);
		inst->AddMember(0x130d, nullptr, 0);
		inst->AddMember(0x12ff, (char*)"false", 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x639, (char*)"true", 0);
		inst->AddMember(0x2a8, nullptr, 0);
		inst->AddMember(0xa0c, (char*)"2", 0);
		inst->AddMember(0x12dc, nullptr, 0);
		inst->AddMember(0xab9, nullptr, 0);
		inst->AddMember(0xaba, nullptr, 0);
		inst->AddMember(0x130e, nullptr, 0);
		inst->AddMember(0x12ef, nullptr, 0);
		inst->AddMember(0x1300, nullptr, 0);
		inst->AddMember(0x130f, nullptr, 0);
		inst->AddMember(0x12eb, nullptr, 0);
		inst->AddMember(0x1303, nullptr, 0);
		inst->AddMember(0x1305, nullptr, 0);
		inst->AddMember(0x12fc, nullptr, 0);
		inst->AddMember(0x12fd, nullptr, 0);
		inst->AddMember(0x12fe, nullptr, 0);
		inst->AddMember(0x1304, nullptr, 0);
		inst->AddMember(0x12ed, (char*)"1.000000", 0);
		inst->AddMember(0x1310, (char*)"0.000000", 0);
		inst->AddMember(0x1311, (char*)"0.000000", 0);
		inst->AddMember(0x618, nullptr, 0);
		inst->AddMember(0x1312, (char*)"0.000000", 0);
		inst->AddMember(0x1313, (char*)"0.000000", 0);
		inst->AddMember(0x1314, (char*)"0.000000", 0);
		inst->AddMember(0x1315, (char*)"0.000000", 0);
		inst->AddMember(0x1316, (char*)"0.000000", 0);
		inst->AddMember(0x1317, nullptr, 0);
		inst->AddMember(0xab3, nullptr, 0);
		inst->AddMember(0x637, (char*)"false", 0);
		inst->AddMember(0x12f0, (char*)"false", 0);
		inst->AddMember(0x1318, nullptr, 0);
		inst->AddMember(0x1319, nullptr, 0);
		inst->AddMember(0x131a, nullptr, 0);
		inst->AddMember(0x131b, nullptr, 0);
		inst->AddMember(0x12e4, nullptr, 0);
		inst->AddMember(0x131c, nullptr, 0);
		inst->AddMember(0x12e5, nullptr, 0);
		inst->AddMember(0x12e7, nullptr, 0);
		inst->AddMember(0x131d, nullptr, 0);
		inst->AddMember(0x191, nullptr, 0);
		inst->AddMember(0x619, nullptr, 0);
		inst->AddMember(0x94b, nullptr, 0);
		inst->AddMember(0x94c, nullptr, 0);
		inst->AddMember(0x131e, nullptr, 0);
		inst->AddMember(0x131f, nullptr, 0);
		inst->AddMember(0x1320, nullptr, 0);
		inst->AddMember(0x1321, nullptr, 0);
		inst->AddMember(0x12dd, nullptr, 0);
		inst->AddMember(0x12ee, nullptr, 0);
		inst->AddMember(0x1322, nullptr, 0);
		inst->AddMember(0xab8, nullptr, 0);
		inst->AddMember(0xab7, nullptr, 0);
		inst->AddMember(0x12de, (char*)"false", 0);
		inst->AddMember(0x62e, nullptr, 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x6ed, (char*)"false", 0);
		//	TODO: unported 19 method handler(s) and 19 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Destroyable_Object::Create();