class database_taxipoint : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_taxipoint", "Node", false, false);
		
		inst->AddMember(0xea2, nullptr, 0);
		inst->AddMember(0x1392, (char*)"1", 0);
		inst->AddMember(0xe9f, (char*)"2", 0);
		inst->AddMember(0x1393, (char*)"true", 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0xbd5, nullptr, 0);
		inst->AddMember(0x1394, nullptr, 0);
		inst->AddMember(0x1395, nullptr, 0);
		inst->AddMember(0x1396, nullptr, 0);
		inst->AddMember(0x1397, nullptr, 0);
		inst->AddMember(0xbd4, (char*)"false", 0);
		//	TODO: unported 6 method handler(s) and 13 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_taxipoint::Create();