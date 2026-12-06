class database_master_bullet_drop : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_master_bullet_drop", "Node", false, false);
		
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x1248, (char*)"0.000000", 0);
		inst->AddMember(0x1249, (char*)"10.000000", 0);
		inst->AddMember(0x124a, (char*)"20.000000", 0);
		inst->AddMember(0x124b, (char*)"30.000000", 0);
		inst->AddMember(0x124c, (char*)"40.000000", 0);
		inst->AddMember(0x124d, (char*)"60.000000", 0);
		inst->AddMember(0x124e, (char*)"80.000000", 0);
		inst->AddMember(0x124f, (char*)"100.000000", 0);
		inst->AddMember(0x1250, (char*)"150.000000", 0);
		inst->AddMember(0x1251, (char*)"200.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x146a, (char*)"3", 0);
		inst->AddMember(0x146b, (char*)"3", 0);
		inst->AddMember(0x146c, (char*)"3", 0);
		inst->AddMember(0x146d, (char*)"3", 0);
		inst->AddMember(0x146e, (char*)"3", 0);
		inst->AddMember(0x146f, (char*)"3", 0);
		inst->AddMember(0x1470, (char*)"3", 0);
		inst->AddMember(0x1471, (char*)"3", 0);
		inst->AddMember(0x1472, (char*)"3", 0);
		inst->AddMember(0x1473, (char*)"3", 0);
		inst->AddMember(0x1474, (char*)"3", 0);
		inst->AddMember(0x1475, (char*)"3", 0);
		inst->AddMember(0x1476, (char*)"3", 0);
		inst->AddMember(0x1477, (char*)"3", 0);
		inst->AddMember(0x1478, (char*)"3", 0);
		inst->AddMember(0x1479, (char*)"3", 0);
		inst->AddMember(0x147a, (char*)"3", 0);
		inst->AddMember(0x1247, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_master_bullet_drop::Create();