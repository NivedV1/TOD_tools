class character_powerup_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_powerup_ctrl", "Node", false, false);
		
		inst->AddMember(0x15dc, nullptr, 0);
		inst->AddMember(0x15dd, nullptr, 0);
		inst->AddMember(0x1509, nullptr, 0);
		inst->AddMember(0x15de, nullptr, 0);
		inst->AddMember(0x8d4, nullptr, 0);
		inst->AddMember(0x15df, nullptr, 0);
		inst->AddMember(0xb51, nullptr, 0);
		inst->AddMember(0x8d3, nullptr, 0);
		inst->AddMember(0x15e0, nullptr, 0);
		//	TODO: unported 24 method handler(s) and 34 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_powerup_ctrl::Create();