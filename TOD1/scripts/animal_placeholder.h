class animal_placeholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("animal_placeholder", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"6", 0);
		inst->AddMember(0x27f, (char*)"8", 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x281, (char*)"0", 0);
		inst->AddMember(0xaff, (char*)"0", 0);
		inst->AddMember(0x286, nullptr, 0);
		inst->AddMember(0x283, (char*)"false", 0);
		inst->AddMember(0x284, (char*)"0.000000", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0x2b7, (char*)"0", 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0xa7d, nullptr, 0);
		inst->AddMember(0xa89, (char*)"false", 0);
		inst->AddMember(0xa8a, nullptr, 0);
		inst->AddMember(0xafa, (char*)"false", 0);
		inst->AddMember(0x288, nullptr, 0);
		inst->AddMember(0x287, nullptr, 0);
		//	TODO: unported 10 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

animal_placeholder::Create();