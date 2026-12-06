class master_control_save_ctrl_PS2 : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_save_ctrl_PS2", "Node", false, false);
		
		inst->AddMember(0xb62, nullptr, 0);
		inst->AddMember(0xc15, nullptr, 0);
		inst->AddMember(0xc16, (char*)"false", 0);
		inst->AddMember(0xbf1, (char*)"0", 0);
		inst->AddMember(0xb61, (char*)"0", 0);
		inst->AddMember(0xbf2, (char*)"400", 0);
		inst->AddMember(0xbf3, (char*)"320", 0);
		inst->AddMember(0x81c, nullptr, 0);
		inst->AddMember(0x7fe, nullptr, 0);
		inst->AddMember(0x8d5, nullptr, 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0xbf4, nullptr, 0);
		inst->AddMember(0xbf5, (char*)"1", 0);
		inst->AddMember(0xbf6, (char*)"88", 0);
		inst->AddMember(0xbf7, (char*)"82", 0);
		inst->AddMember(0xbf8, (char*)"186", 0);
		inst->AddMember(0xbf9, (char*)"121", 0);
		inst->AddMember(0xbfa, nullptr, 0);
		inst->AddMember(0xbfb, (char*)"false", 0);
		inst->AddMember(0xbfc, (char*)"-1", 0);
		inst->AddMember(0xbff, nullptr, 0);
		inst->AddMember(0xc17, nullptr, 0);
		inst->AddMember(0x8d9, nullptr, 0);
		inst->AddMember(0xbfe, nullptr, 0);
		inst->AddMember(0xc00, nullptr, 0);
		//	TODO: unported 28 method handler(s) and 34 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_save_ctrl_PS2::Create();