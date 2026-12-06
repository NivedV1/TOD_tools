class GateRoot : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("GateRoot", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"22", 0);
		inst->AddMember(0x9ae, nullptr, 0);
		inst->AddMember(0x9ad, nullptr, 0);
		inst->AddMember(0x9c3, nullptr, 0);
		inst->AddMember(0x9be, (char*)"90.000000", 0);
		inst->AddMember(0x9bf, (char*)"90.000000", 0);
		inst->AddMember(0x9c0, (char*)"5.000000", 0);
		inst->AddMember(0x9c1, (char*)"5.000000", 0);
		inst->AddMember(0x9b7, (char*)"1.000000", 0);
		inst->AddMember(0x9b8, (char*)"1.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x9c2, (char*)"true", 0);
		inst->AddMember(0x9b0, (char*)"false", 0);
		inst->AddMember(0x9a8, (char*)"55", 0);
		inst->AddMember(0x9ac, (char*)"false", 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0x9ba, nullptr, 0);
		inst->AddMember(0x9bb, nullptr, 0);
		inst->AddMember(0x9bc, nullptr, 0);
		inst->AddMember(0x9bd, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

GateRoot::Create();