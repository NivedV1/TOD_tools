class character_deathpose : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_deathpose", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"18", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x69f, nullptr, 0);
		inst->AddMember(0x15c6, (char*)"0.000000", 0);
		inst->AddMember(0x282, (char*)"false", 0);
		inst->AddMember(0x616, nullptr, 0);
		inst->AddMember(0xa45, nullptr, 0);
		inst->AddMember(0x166e, nullptr, 0);
		inst->AddMember(0x166f, nullptr, 0);
		inst->AddMember(0x1670, nullptr, 0);
		inst->AddMember(0x1671, nullptr, 0);
		inst->AddMember(0x62a, (char*)"9", 0);
		inst->AddMember(0x62b, (char*)"0", 0);
		//	TODO: unported 7 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_deathpose::Create();