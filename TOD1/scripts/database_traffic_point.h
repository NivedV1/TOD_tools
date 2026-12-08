class database_traffic_point : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_traffic_point", "NodeSpatial", false, false);
		
		inst->AddMember(0x1389, nullptr, 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x138a, nullptr, 0);
		inst->AddMember(0x138b, (char*)"2.500000", 0);
		inst->AddMember(0x138c, (char*)"2.500000", 0);
		inst->AddMember(0x138d, (char*)"2.500000", 0);
		inst->AddMember(0x138e, nullptr, 0);
		inst->AddMember(0x98c, nullptr, 0);
		inst->AddMember(0x6af, nullptr, 0);
		inst->AddMember(0x7c4, nullptr, 0);
		inst->AddMember(0x98e, nullptr, 0);
		//	TODO: unported 4 method handler(s) and 14 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_traffic_point::Create();