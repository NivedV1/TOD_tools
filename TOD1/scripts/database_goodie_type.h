class database_goodie_type : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_goodie_type", "Node", false, false);
		
		inst->AddMember(0x10ab, (char*)"50.000000", 0);
		inst->AddMember(0x10ac, (char*)"75.000000", 0);
		inst->AddMember(0x10b0, (char*)"2.000000", 0);
		inst->AddMember(0xb50, (char*)"15.000000", 0);
		inst->AddMember(0x11c2, (char*)"200.000000", 0);
		inst->AddMember(0x11c3, (char*)"300.000000", 0);
		inst->AddMember(0x10b1, (char*)"1.000000", 0);
		inst->AddMember(0x10b2, (char*)"1.000000", 0);
		inst->AddMember(0x10b3, (char*)"1.000000", 0);
		inst->AddMember(0x10b4, (char*)"1.000000", 0);
		inst->AddMember(0x10b5, (char*)"1.000000", 0);
		inst->AddMember(0x10b6, (char*)"1.000000", 0);
		inst->AddMember(0x10b7, (char*)"1.000000", 0);
		inst->AddMember(0x10b8, (char*)"1.000000", 0);
		inst->AddMember(0x10b9, (char*)"1.000000", 0);
		inst->AddMember(0x10ba, (char*)"1.000000", 0);
		inst->AddMember(0x11c4, (char*)"1.000000", 0);
		inst->AddMember(0x10ad, (char*)"1.000000", 0);
		inst->AddMember(0x10ae, (char*)"1.000000", 0);
		inst->AddMember(0x10af, (char*)"1.000000", 0);
		inst->AddMember(0x11c5, (char*)"2000.000000", 0);
		inst->AddMember(0x11c6, (char*)"5000.000000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_goodie_type::Create();