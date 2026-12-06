class database_model_stats : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_model_stats", "Node", false, false);
		
		inst->AddMember(0x11b6, nullptr, 0);
		inst->AddMember(0x619, (char*)"0.000000", 0);
		inst->AddMember(0xe0, (char*)"0.800000", 0);
		inst->AddMember(0xada, (char*)"0.000000", 0);
		inst->AddMember(0x1442, (char*)"0.200000", 0);
		inst->AddMember(0x1443, (char*)"0", 0);
		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0x1242, (char*)"10", 0);
		inst->AddMember(0x1355, (char*)"5", 0);
		inst->AddMember(0x7c5, nullptr, 0);
		inst->AddMember(0xa2b, (char*)"0.000000", 0);
		inst->AddMember(0x1444, (char*)"0.000000", 0);
		inst->AddMember(0x1445, (char*)"3.000000", 0);
		inst->AddMember(0x1446, (char*)"4.000000", 0);
		inst->AddMember(0x1447, (char*)"3.000000", 0);
		inst->AddMember(0x1448, (char*)"4.000000", 0);
		inst->AddMember(0x1449, (char*)"1.000000", 0);
		inst->AddMember(0x144a, (char*)"3.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x144b, (char*)"50.000000", 0);
		inst->AddMember(0x144c, (char*)"15.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x144d, (char*)"50.000000", 0);
		inst->AddMember(0x144e, (char*)"50.000000", 0);
		inst->AddMember(0x144f, (char*)"50.000000", 0);
		inst->AddMember(0x1450, (char*)"50.000000", 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0x1451, (char*)"20.000000", 0);
		inst->AddMember(0x1452, (char*)"20.000000", 0);
		inst->AddMember(0x1453, (char*)"0.000000", 0);
		inst->AddMember(0x1454, (char*)"0.000000", 0);
		inst->AddMember(0x1455, (char*)"0.000000", 0);
		inst->AddMember(0x1456, (char*)"0.000000", 0);
		inst->AddMember(0x1457, (char*)"0.000000", 0);
		inst->AddMember(0x1458, (char*)"0.000000", 0);
		inst->AddMember(0x1459, (char*)"0.000000", 0);
		inst->AddMember(0x145a, (char*)"0.000000", 0);
		inst->AddMember(0x145b, (char*)"false", 0);
		inst->AddMember(0x145c, (char*)"15.000000", 0);
		inst->AddMember(0xa3, nullptr, 0);
		inst->AddMember(0x294, (char*)"0", 0);
		inst->AddMember(0x298, (char*)"1", 0);
		inst->AddMember(0xac3, (char*)"0.000000", 0);
		inst->AddMember(0xa4c, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_model_stats::Create();