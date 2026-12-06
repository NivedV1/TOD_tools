class HUD_DPad_selector_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_DPad_selector_ctrl", "Node", false, false);
		
		inst->AddMember(0x1080, nullptr, 0);
		inst->AddMember(0x1081, nullptr, 0);
		inst->AddMember(0x1082, nullptr, 0);
		inst->AddMember(0x1083, nullptr, 0);
		inst->AddMember(0x1084, nullptr, 0);
		inst->AddMember(0x1085, nullptr, 0);
		inst->AddMember(0x1086, nullptr, 0);
		inst->AddMember(0xee6, nullptr, 0);
		inst->AddMember(0xee7, nullptr, 0);
		inst->AddMember(0x1077, nullptr, 0);
		//	TODO: unported 5 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_DPad_selector_ctrl::Create();