class HUD_bracket_sub_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_bracket_sub_ctrl", "Node", false, false);
		
		inst->AddMember(0x10c7, nullptr, 0);
		inst->AddMember(0x10c8, nullptr, 0);
		inst->AddMember(0x10c9, nullptr, 0);
		inst->AddMember(0x10ca, nullptr, 0);
		inst->AddMember(0x10cb, nullptr, 0);
		inst->AddMember(0x10cc, nullptr, 0);
		inst->AddMember(0x10cd, nullptr, 0);
		//	TODO: unported 3 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_bracket_sub_ctrl::Create();