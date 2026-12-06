class database_junction_point : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_junction_point", "Node", false, false);
		
		inst->AddMember(0x98a, (char*)"2", 0);
		inst->AddMember(0x98d, (char*)"15.000000", 0);
		inst->AddMember(0x98b, (char*)"0", 0);
		inst->AddMember(0xaa3, (char*)"true", 0);
		inst->AddMember(0x1480, (char*)"false", 0);
		inst->AddMember(0x1481, (char*)"false", 0);
		inst->AddMember(0x1482, (char*)"2.500000", 0);
		inst->AddMember(0x1483, nullptr, 0);
		//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_junction_point::Create();