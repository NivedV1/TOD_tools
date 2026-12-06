class database_mission_objective : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_mission_objective", "Node", false, false);
		
		inst->AddMember(0x1054, (char*)"0", 0);
		inst->AddMember(0xf6, (char*)"false", 0);
		inst->AddMember(0x1055, (char*)"false", 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0x1057, nullptr, 0);
		inst->AddMember(0x1464, (char*)"true", 0);
		inst->AddMember(0x7d2, (char*)"0", 0);
		inst->AddMember(0x1056, (char*)"3", 0);
		inst->AddMember(0x1465, (char*)"true", 0);
		inst->AddMember(0x1347, (char*)"true", 0);
		inst->AddMember(0x1346, (char*)"true", 0);
		inst->AddMember(0x8c9, nullptr, 0);
		//	TODO: unported 8 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_mission_objective::Create();