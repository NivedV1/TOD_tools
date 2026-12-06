class HUD_power_up_rewind_icon_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_power_up_rewind_icon_ctrl", "Node", false, false);
		
		inst->AddMember(0xee6, nullptr, 0);
		inst->AddMember(0xee7, nullptr, 0);
		inst->AddMember(0xee8, nullptr, 0);
		inst->AddMember(0xee9, nullptr, 0);
		inst->AddMember(0xeea, nullptr, 0);
		//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_power_up_rewind_icon_ctrl::Create();