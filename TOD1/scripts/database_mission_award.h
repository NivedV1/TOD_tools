class database_mission_award : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_mission_award", "Node", false, false);
		
		inst->AddMember(0xb55, (char*)"true", 0);
		inst->AddMember(0xb43, nullptr, 0);
		inst->AddMember(0xea6, nullptr, 0);
		inst->AddMember(0x1044, nullptr, 0);
		inst->AddMember(0xb56, nullptr, 0);
		inst->AddMember(0x1046, nullptr, 0);
		inst->AddMember(0x1053, (char*)"0", 0);
		inst->AddMember(0xb5b, nullptr, 0);
		inst->AddMember(0xb58, (char*)"1", 0);
		inst->AddMember(0xb5f, nullptr, 0);
		inst->AddMember(0xb63, nullptr, 0);
		inst->AddMember(0xb64, nullptr, 0);
		inst->AddMember(0xb57, nullptr, 0);
		inst->AddMember(0x1042, nullptr, 0);
		inst->AddMember(0x1041, (char*)"1", 0);
		inst->AddMember(0xb45, (char*)"0", 0);
		inst->AddMember(0x105d, (char*)"0", 0);
		inst->AddMember(0x1040, nullptr, 0);
		inst->AddMember(0x103f, (char*)"1", 0);
		inst->AddMember(0xb46, (char*)"0", 0);
		inst->AddMember(0x103e, nullptr, 0);
		inst->AddMember(0x103d, (char*)"1", 0);
		inst->AddMember(0xb47, (char*)"0", 0);
		inst->AddMember(0xb5d, (char*)"false", 0);
		inst->AddMember(0xb69, nullptr, 0);
		inst->AddMember(0xb65, nullptr, 0);
		inst->AddMember(0xb59, (char*)"-1", 0);
		inst->AddMember(0xa3e, (char*)"false", 0);
		inst->AddMember(0x1468, (char*)"true", 0);
		inst->AddMember(0xb44, (char*)"1", 0);
		inst->AddMember(0xd12, nullptr, 0);
		inst->AddMember(0xd13, nullptr, 0);
		inst->AddMember(0xd14, nullptr, 0);
		inst->AddMember(0xd0f, nullptr, 0);
		inst->AddMember(0xd0e, nullptr, 0);
		inst->AddMember(0xd11, nullptr, 0);
		inst->AddMember(0xd10, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_mission_award::Create();