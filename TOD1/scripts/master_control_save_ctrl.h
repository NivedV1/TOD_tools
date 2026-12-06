class master_control_save_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_save_ctrl", "Node", false, false);
		
		inst->AddMember(0xc1a, nullptr, 0);
		inst->AddMember(0xc06, nullptr, 0);
		inst->AddMember(0xc04, nullptr, 0);
		inst->AddMember(0xc1b, nullptr, 0);
		inst->AddMember(0xc1c, (char*)"0", 0);
		inst->AddMember(0xc1d, (char*)"15", 0);
		inst->AddMember(0xc1e, nullptr, 0);
		inst->AddMember(0xc1f, nullptr, 0);
		inst->AddMember(0xc05, (char*)"1", 0);
		inst->AddMember(0xb62, nullptr, 0);
		inst->AddMember(0xb61, nullptr, 0);
		inst->AddMember(0xc07, nullptr, 0);
		inst->AddMember(0xbfa, nullptr, 0);
		inst->AddMember(0x8d8, nullptr, 0);
		inst->AddMember(0xc03, (char*)"0", 0);
		inst->AddMember(0xc20, nullptr, 0);
		inst->AddMember(0xc0e, nullptr, 0);
		inst->AddMember(0xc21, nullptr, 0);
		inst->AddMember(0xc22, nullptr, 0);
		inst->AddMember(0xc23, nullptr, 0);
		inst->AddMember(0xc24, nullptr, 0);
		inst->AddMember(0xc25, nullptr, 0);
		inst->AddMember(0xc26, nullptr, 0);
		inst->AddMember(0xc27, nullptr, 0);
		inst->AddMember(0xc28, nullptr, 0);
		inst->AddMember(0xc29, nullptr, 0);
		inst->AddMember(0xc2a, nullptr, 0);
		inst->AddMember(0xc02, nullptr, 0);
		inst->AddMember(0xc2b, nullptr, 0);
		inst->AddMember(0xc2c, nullptr, 0);
		inst->AddMember(0xc2d, nullptr, 0);
		inst->AddMember(0xc2e, nullptr, 0);
		inst->AddMember(0xc2f, nullptr, 0);
		inst->AddMember(0xc30, nullptr, 0);
		inst->AddMember(0xc31, nullptr, 0);
		inst->AddMember(0xc32, nullptr, 0);
		inst->AddMember(0xc33, nullptr, 0);
		inst->AddMember(0xc18, nullptr, 0);
		inst->AddMember(0xc34, nullptr, 0);
		inst->AddMember(0xc35, nullptr, 0);
		inst->AddMember(0xc36, nullptr, 0);
		inst->AddMember(0xc37, nullptr, 0);
		inst->AddMember(0xc38, nullptr, 0);
		inst->AddMember(0xc39, nullptr, 0);
		inst->AddMember(0xc3a, nullptr, 0);
		inst->AddMember(0xc3b, nullptr, 0);
		inst->AddMember(0xbfd, nullptr, 0);
		inst->AddMember(0xc3c, nullptr, 0);
		inst->AddMember(0xc08, nullptr, 0);
		inst->AddMember(0xc09, nullptr, 0);
		inst->AddMember(0xc0a, nullptr, 0);
		inst->AddMember(0xc3d, nullptr, 0);
		inst->AddMember(0xc3e, nullptr, 0);
		inst->AddMember(0xc3f, nullptr, 0);
		inst->AddMember(0xc0d, nullptr, 0);
		inst->AddMember(0xc40, nullptr, 0);
		inst->AddMember(0xc41, nullptr, 0);
		inst->AddMember(0xc42, nullptr, 0);
		inst->AddMember(0xbff, nullptr, 0);
		inst->AddMember(0xc43, nullptr, 0);
		inst->AddMember(0xc44, nullptr, 0);
		inst->AddMember(0xc45, nullptr, 0);
		inst->AddMember(0xc14, (char*)"0", 0);
		inst->AddMember(0xc13, (char*)"0", 0);
		inst->AddMember(0xb36, nullptr, 0);
		inst->AddMember(0xc19, (char*)"true", 0);
		inst->AddMember(0xc46, nullptr, 0);
		inst->AddMember(0xc47, nullptr, 0);
		inst->AddMember(0xc48, (char*)"false", 0);
		inst->AddMember(0xc49, (char*)"0", 0);
		inst->AddMember(0xc4a, (char*)"-1", 0);
		inst->AddMember(0xc4b, (char*)"114.000000", 0);
		inst->AddMember(0xc4c, (char*)"537.000000", 0);
		inst->AddMember(0xc4d, (char*)"22.000000", 0);
		//	TODO: unported 26 method handler(s) and 21 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_save_ctrl::Create();