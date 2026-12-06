class database_pedestrian_group : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_pedestrian_group", "Node", false, false);
		
		inst->AddMember(0xa9f, nullptr, 0);
		inst->AddMember(0x2ab, (char*)"3", 0);
		inst->AddMember(0x1437, (char*)"52", 0);
		inst->AddMember(0x1419, (char*)"0.000000", 0);
		inst->AddMember(0x1438, (char*)"52", 0);
		inst->AddMember(0x141b, (char*)"0.000000", 0);
		inst->AddMember(0x1439, (char*)"52", 0);
		inst->AddMember(0x141d, (char*)"0.000000", 0);
		inst->AddMember(0x143a, (char*)"52", 0);
		inst->AddMember(0x141f, (char*)"0.000000", 0);
		inst->AddMember(0x143b, (char*)"52", 0);
		inst->AddMember(0x143c, (char*)"0.000000", 0);
		inst->AddMember(0x143d, (char*)"52", 0);
		inst->AddMember(0x143e, (char*)"0.000000", 0);
		//	TODO: unported 2 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_pedestrian_group::Create();