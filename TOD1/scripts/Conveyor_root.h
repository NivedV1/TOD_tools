class Conveyor_root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Conveyor_root", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"23", 0);
		inst->AddMember(0x12c1, (char*)"2.000000", 0);
		inst->AddMember(0x12c2, (char*)"false", 0);
		inst->AddMember(0x12c3, (char*)"true", 0);
		inst->AddMember(0x12c4, (char*)"false", 0);
		inst->AddMember(0x12c5, nullptr, 0);
		inst->AddMember(0x12c6, nullptr, 0);
		inst->AddMember(0x12c7, nullptr, 0);
		inst->AddMember(0x12c8, nullptr, 0);
		inst->AddMember(0x12c9, nullptr, 0);
		inst->AddMember(0x12ca, nullptr, 0);
		inst->AddMember(0x12cb, nullptr, 0);
		inst->AddMember(0x12cc, nullptr, 0);
		inst->AddMember(0x12cd, nullptr, 0);
		inst->AddMember(0x12ce, nullptr, 0);
		inst->AddMember(0x12cf, nullptr, 0);
		inst->AddMember(0x12d0, nullptr, 0);
		inst->AddMember(0x12d1, nullptr, 0);
		inst->AddMember(0x12d2, (char*)"false", 0);
		inst->AddMember(0x12d3, (char*)"0.000000", 0);
		inst->AddMember(0x12d4, (char*)"0", 0);
		inst->AddMember(0x12d5, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//	TODO: unported 3 method handler(s) and 10 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Conveyor_root::Create();