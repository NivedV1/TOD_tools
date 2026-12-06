class database_weapon_subtype : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_weapon_subtype", "Node", false, false);
		
		inst->AddMember(0x1252, nullptr, 0);
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0x78, nullptr, 0);
		inst->AddMember(0x1134, nullptr, 0);
		inst->AddMember(0xa76, nullptr, 0);
		inst->AddMember(0x114c, nullptr, 0);
		inst->AddMember(0x114d, nullptr, 0);
		inst->AddMember(0x114e, nullptr, 0);
		inst->AddMember(0x115b, nullptr, 0);
		inst->AddMember(0x1236, nullptr, 0);
		inst->AddMember(0x1238, nullptr, 0);
		inst->AddMember(0x1152, nullptr, 0);
		inst->AddMember(0x111f, nullptr, 0);
		inst->AddMember(0x1153, nullptr, 0);
		inst->AddMember(0xf5d, nullptr, 0);
		inst->AddMember(0xc7c, nullptr, 0);
		inst->AddMember(0xa2c, nullptr, 0);
		inst->AddMember(0x1253, nullptr, 0);
		inst->AddMember(0x1254, nullptr, 0);
		inst->AddMember(0xaee, nullptr, 0);
		inst->AddMember(0xaf0, nullptr, 0);
		inst->AddMember(0x1d9, nullptr, 0);
		inst->AddMember(0x1237, (char*)"true", 0);
		inst->AddMember(0x1256, nullptr, 0);
		inst->AddMember(0x1255, nullptr, 0);
		inst->AddMember(0x1257, nullptr, 0);
		inst->AddMember(0x112c, nullptr, 0);
		inst->AddMember(0x1258, nullptr, 0);
		inst->AddMember(0x1130, nullptr, 0);
		inst->AddMember(0x1259, nullptr, 0);
		inst->AddMember(0x125a, nullptr, 0);
		inst->AddMember(0xbcd, nullptr, 0);
		inst->AddMember(0x1242, nullptr, 0);
		inst->AddMember(0x1355, nullptr, 0);
		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0x1356, (char*)"0.000000", 0);
		inst->AddMember(0x1357, (char*)"0", 0);
		inst->AddMember(0x1358, (char*)"0", 0);
		inst->AddMember(0x1359, nullptr, 0);
		inst->AddMember(0x135a, nullptr, 0);
		inst->AddMember(0x135b, nullptr, 0);
		inst->AddMember(0x135c, nullptr, 0);
		inst->AddMember(0x135d, (char*)"0.000000", 0);
		inst->AddMember(0x135e, (char*)"1.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x135f, (char*)"0.000000", 0);
		inst->AddMember(0x1360, (char*)"0.000000", 0);
		inst->AddMember(0x1361, (char*)"0.000000", 0);
		inst->AddMember(0x1362, (char*)"0.000000", 0);
		inst->AddMember(0x1363, (char*)"0.000000", 0);
		inst->AddMember(0x1364, (char*)"0.000000", 0);
		inst->AddMember(0x1365, (char*)"0.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x1366, (char*)"0.000000", 0);
		inst->AddMember(0x1367, (char*)"0.000000", 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0x1368, (char*)"0.000000", 0);
		inst->AddMember(0x1369, (char*)"0.000000", 0);
		inst->AddMember(0x136a, (char*)"0.000000", 0);
		inst->AddMember(0x136b, nullptr, 0);
		inst->AddMember(0x136c, nullptr, 0);
		inst->AddMember(0x136d, nullptr, 0);
		inst->AddMember(0x136e, nullptr, 0);
		inst->AddMember(0x136f, nullptr, 0);
		inst->AddMember(0xaf2, (char*)"false", 0);
		inst->AddMember(0x1235, (char*)"false", 0);
		inst->AddMember(0xd5a, (char*)"false", 0);
		inst->AddMember(0x10fa, (char*)"false", 0);
		inst->AddMember(0xd5b, (char*)"false", 0);
		inst->AddMember(0x1370, (char*)"false", 0);
		inst->AddMember(0xa3, nullptr, 0);
		inst->AddMember(0x1371, (char*)"0", 0);
		inst->AddMember(0x1372, (char*)"0", 0);
		inst->AddMember(0x1349, (char*)"0", 0);
		inst->AddMember(0xab, nullptr, 0);
		inst->AddMember(0x1243, (char*)"0.500000", 0);
		inst->AddMember(0x1244, (char*)"2.000000", 0);
		inst->AddMember(0x1245, (char*)"0.250000", 0);
		inst->AddMember(0x1246, (char*)"1.000000", 0);
		inst->AddMember(0xaed, nullptr, 0);
		inst->AddMember(0x1373, (char*)"0.000000", 0);
		inst->AddMember(0x1374, (char*)"0.000000", 0);
		inst->AddMember(0x291, (char*)"1", 0);
		inst->AddMember(0xb3, nullptr, 0);
		inst->AddMember(0x10f4, (char*)"0", 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_weapon_subtype::Create();