class character_trigger_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_trigger_ctrl", "CollisionProbe", false, false);
		
		inst->AddMember(0x12b9, nullptr, 0);
		inst->AddMember(0x1522, nullptr, 0);
		inst->AddMember(0x12bb, nullptr, 0);
		inst->AddMember(0x1523, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x1524, (char*)"false", 0);
		inst->AddMember(0x1525, (char*)"0.150000", 0);
		inst->AddMember(0x1526, (char*)"0.000000", 0);
		inst->AddMember(0x1527, nullptr, 0);
		inst->AddMember(0x1528, nullptr, 0);
		inst->AddMember(0x1529, (char*)"false", 0);
		inst->AddMember(0x152a, (char*)"0.000000", 0);
		inst->AddMember(0x152b, nullptr, 0);
		inst->AddMember(0x152c, nullptr, 0);
		inst->AddMember(0x152d, nullptr, 0);
		inst->AddMember(0x152e, nullptr, 0);
		inst->AddMember(0x152f, nullptr, 0);
		inst->AddMember(0x1530, nullptr, 0);
		inst->AddMember(0x1531, nullptr, 0);
		//	TODO: unported 12 method handler(s) and 25 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_trigger_ctrl::Create();