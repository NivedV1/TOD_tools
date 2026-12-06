class database_pedestrian_type : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_pedestrian_type", "Node", false, false);
		
		inst->AddMember(0xa9f, nullptr, 0);
		inst->AddMember(0xacc, nullptr, 0);
		inst->AddMember(0xacd, nullptr, 0);
		inst->AddMember(0xace, (char*)"17", 0);
		inst->AddMember(0xacf, (char*)"17", 0);
		inst->AddMember(0x1415, nullptr, 0);
		inst->AddMember(0x1416, nullptr, 0);
		inst->AddMember(0x1417, nullptr, 0);
		inst->AddMember(0x1418, nullptr, 0);
		inst->AddMember(0x1419, nullptr, 0);
		inst->AddMember(0x141a, nullptr, 0);
		inst->AddMember(0x141b, nullptr, 0);
		inst->AddMember(0x141c, nullptr, 0);
		inst->AddMember(0x141d, nullptr, 0);
		inst->AddMember(0x141e, nullptr, 0);
		inst->AddMember(0x141f, nullptr, 0);
		inst->AddMember(0x1420, (char*)"8", 0);
		inst->AddMember(0x1421, (char*)"100.000000", 0);
		inst->AddMember(0x1422, (char*)"7", 0);
		inst->AddMember(0x1423, (char*)"0.000000", 0);
		inst->AddMember(0x1424, (char*)"7", 0);
		inst->AddMember(0x1425, (char*)"0.000000", 0);
		inst->AddMember(0x1426, (char*)"7", 0);
		inst->AddMember(0x1427, (char*)"0.000000", 0);
		inst->AddMember(0x1428, (char*)"4", 0);
		inst->AddMember(0x1429, (char*)"100.000000", 0);
		inst->AddMember(0x142a, (char*)"0", 0);
		inst->AddMember(0x142b, (char*)"0.000000", 0);
		inst->AddMember(0x142c, (char*)"0", 0);
		inst->AddMember(0x142d, (char*)"0.000000", 0);
		inst->AddMember(0x142e, (char*)"4", 0);
		inst->AddMember(0x142f, (char*)"100.000000", 0);
		inst->AddMember(0x1430, (char*)"0", 0);
		inst->AddMember(0x1431, (char*)"0.000000", 0);
		inst->AddMember(0x1432, (char*)"0", 0);
		inst->AddMember(0x1433, (char*)"0.000000", 0);
		inst->AddMember(0x1434, (char*)"75.000000", 0);
		inst->AddMember(0x1435, (char*)"25.000000", 0);
		inst->AddMember(0x1436, (char*)"25.000000", 0);
		//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_pedestrian_type::Create();