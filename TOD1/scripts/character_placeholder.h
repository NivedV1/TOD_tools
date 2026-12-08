class character_placeholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("character_placeholder", "CharacterPlaceHolder", false, false);
		
		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0xabd, nullptr, 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0xabe, nullptr, 0);
		inst->AddMember(0xabf, nullptr, 0);
		inst->AddMember(0xac0, nullptr, 0);
		inst->AddMember(0x853, nullptr, 0);
		inst->AddMember(0x8a2, nullptr, 0);
		inst->AddMember(0xac1, nullptr, 0);
		inst->AddMember(0xac2, nullptr, 0);
		inst->AddMember(0xaa0, (char*)"false", 0);
		inst->AddMember(0xac3, (char*)"0.000000", 0);
		inst->AddMember(0xac4, (char*)"0", 0);
		inst->AddMember(0xac5, nullptr, 0);
		inst->AddMember(0xac6, (char*)"0", 0);
		inst->AddMember(0xac7, (char*)"-100", 0);
		inst->AddMember(0xab6, nullptr, 0);
		inst->AddMember(0xac8, nullptr, 0);
		inst->AddMember(0xac9, nullptr, 0);
		inst->AddMember(0xaca, nullptr, 0);
		inst->AddMember(0x6d0, nullptr, 0);
		inst->AddMember(0xacb, (char*)"false", 0);
		//	TODO: unported 37 method handler(s) and 17 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_placeholder::Create();