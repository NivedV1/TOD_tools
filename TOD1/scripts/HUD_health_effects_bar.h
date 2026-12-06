class HUD_health_effects_bar : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_health_effects_bar", "Node", false, false);
		
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x1069, nullptr, 0);
		inst->AddMember(0x106a, nullptr, 0);
		inst->AddMember(0x106b, nullptr, 0);
		inst->AddMember(0x106c, nullptr, 0);
		inst->AddMember(0xe4d, nullptr, 0);
		inst->AddMember(0x106d, nullptr, 0);
		inst->AddMember(0x106e, nullptr, 0);
		//	TODO: unported 7 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_health_effects_bar::Create();