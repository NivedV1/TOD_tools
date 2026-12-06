class HUD_power_up_effects_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_power_up_effects_ctrl", "Node", false, false);
		
		inst->AddMember(0xeeb, nullptr, 0);
		inst->AddMember(0xeec, nullptr, 0);
		inst->AddMember(0xeed, nullptr, 0);
		//	TODO: unported 7 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_power_up_effects_ctrl::Create();