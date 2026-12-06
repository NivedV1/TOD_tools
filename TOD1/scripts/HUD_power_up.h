class HUD_power_up : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_power_up", "Node", false, false);
		
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0xef6, nullptr, 0);
		inst->AddMember(0xd67, nullptr, 0);
		inst->AddMember(0xef7, nullptr, 0);
		inst->AddMember(0xef8, nullptr, 0);
		inst->AddMember(0xef9, nullptr, 0);
		inst->AddMember(0xefa, nullptr, 0);
		inst->AddMember(0xefb, nullptr, 0);
		inst->AddMember(0xefc, nullptr, 0);
		inst->AddMember(0xefd, nullptr, 0);
		inst->AddMember(0xefe, nullptr, 0);
		inst->AddMember(0xeff, nullptr, 0);
		inst->AddMember(0xf00, nullptr, 0);
		inst->AddMember(0xf01, nullptr, 0);
		inst->AddMember(0xf02, nullptr, 0);
		inst->AddMember(0xf03, nullptr, 0);
		inst->AddMember(0xf04, nullptr, 0);
		inst->AddMember(0xf05, nullptr, 0);
		inst->AddMember(0xf06, (char*)"0", 0);
		inst->AddMember(0xf07, (char*)"0", 0);
		inst->AddMember(0xf08, (char*)"0", 0);
		inst->AddMember(0xf09, (char*)"0", 0);
		inst->AddMember(0xf0a, (char*)"0", 0);
		inst->AddMember(0xf0b, (char*)"0", 0);
		inst->AddMember(0xf0c, (char*)"0", 0);
		inst->AddMember(0xf0d, (char*)"0", 0);
		inst->AddMember(0xf0e, (char*)"0", 0);
		inst->AddMember(0xf0f, (char*)"0", 0);
		inst->AddMember(0xf10, (char*)"0", 0);
		inst->AddMember(0xf11, (char*)"0", 0);
		//	TODO: unported 11 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_power_up::Create();