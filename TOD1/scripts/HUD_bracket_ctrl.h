class HUD_bracket_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_bracket_ctrl", "Node", false, false);
		
		inst->AddMember(0x10ce, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0xf5c, nullptr, 0);
		inst->AddMember(0x10cf, nullptr, 0);
		inst->AddMember(0x10d0, nullptr, 0);
		inst->AddMember(0x10d1, nullptr, 0);
		inst->AddMember(0x10d2, nullptr, 0);
		inst->AddMember(0x10d3, nullptr, 0);
		//	TODO: unported 9 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_bracket_ctrl::Create();