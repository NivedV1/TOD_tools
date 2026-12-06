class HUD_health_bar : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_health_bar", "Node", false, false);
		
		inst->AddMember(0x1071, (char*)"false", 0);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x1072, nullptr, 0);
		inst->AddMember(0x1073, nullptr, 0);
		inst->AddMember(0x1061, nullptr, 0);
		inst->AddMember(0xdc9, nullptr, 0);
		inst->AddMember(0xe52, nullptr, 0);
		inst->AddMember(0x106f, nullptr, 0);
		inst->AddMember(0xb4e, nullptr, 0);
		inst->AddMember(0x1062, nullptr, 0);
		inst->AddMember(0x1074, nullptr, 0);
		inst->AddMember(0x1075, nullptr, 0);
		inst->AddMember(0x1070, nullptr, 0);
		inst->AddMember(0x1076, nullptr, 0);
		inst->AddMember(0xb4d, nullptr, 0);
		inst->AddMember(0xef9, nullptr, 0);
		inst->AddMember(0x1077, nullptr, 0);
		inst->AddMember(0x1078, nullptr, 0);
		inst->AddMember(0x1079, nullptr, 0);
		//	TODO: unported 9 method handler(s) and 10 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_health_bar::Create();