class master_control_select_powerup_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_select_powerup_ctrl", "Node", false, false);
		
		inst->AddMember(0xbdf, (char*)"false", 0);
		inst->AddMember(0xbe0, (char*)"false", 0);
		inst->AddMember(0xbe1, nullptr, 0);
		inst->AddMember(0xbe2, nullptr, 0);
		inst->AddMember(0xbe3, nullptr, 0);
		inst->AddMember(0xbe4, nullptr, 0);
		inst->AddMember(0xbe5, nullptr, 0);
		inst->AddMember(0xbe6, nullptr, 0);
		inst->AddMember(0xbe7, (char*)"false", 0);
		//	TODO: unported 9 method handler(s) and 28 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_select_powerup_ctrl::Create();