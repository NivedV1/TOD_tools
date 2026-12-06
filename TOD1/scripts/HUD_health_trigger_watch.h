class HUD_health_trigger_watch : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_health_trigger_watch", "Node", false, false);
		
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x1061, nullptr, 0);
		inst->AddMember(0xdc9, nullptr, 0);
		inst->AddMember(0xe52, nullptr, 0);
		inst->AddMember(0x1062, nullptr, 0);
		inst->AddMember(0x1063, nullptr, 0);
		inst->AddMember(0x1064, nullptr, 0);
		inst->AddMember(0x1065, nullptr, 0);
		inst->AddMember(0x1066, nullptr, 0);
		inst->AddMember(0xef9, nullptr, 0);
		inst->AddMember(0x1067, nullptr, 0);
		inst->AddMember(0x1068, nullptr, 0);
		//	TODO: unported 10 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_health_trigger_watch::Create();