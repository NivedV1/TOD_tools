class character_deathpose_placeholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_deathpose_placeholder", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"7", 0);
		inst->AddMember(0x27f, (char*)"9", 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x281, (char*)"0", 0);
		inst->AddMember(0xaf7, (char*)"false", 0);
		inst->AddMember(0xaf8, nullptr, 0);
		inst->AddMember(0xaf9, nullptr, 0);
		inst->AddMember(0x283, (char*)"false", 0);
		inst->AddMember(0x284, (char*)"0.000000", 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0x2b7, (char*)"0", 0);
		inst->AddMember(0xab5, (char*)"-1", 0);
		inst->AddMember(0xab6, nullptr, 0);
		inst->AddMember(0x280, (char*)"0", 0);
		inst->AddMember(0xa7d, nullptr, 0);
		inst->AddMember(0xa89, (char*)"false", 0);
		inst->AddMember(0xa8a, nullptr, 0);
		inst->AddMember(0xafa, (char*)"false", 0);
		inst->AddMember(0x288, nullptr, 0);
		inst->AddMember(0x287, nullptr, 0);
		inst->AddMember(0x285, nullptr, 0);
		inst->AddMember(0x2af, nullptr, 0);
		inst->AddMember(0x286, nullptr, 0);
		inst->AddMember(0x2b0, (char*)"-1", 0);
		inst->AddMember(0xafb, nullptr, 0);
		inst->AddMember(0xafc, nullptr, 0);
		inst->AddMember(0xafd, nullptr, 0);
		inst->AddMember(0xafe, (char*)"false", 0);
		//	TODO: unported 12 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_deathpose_placeholder::Create();