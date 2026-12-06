class HUD_SettingsMenu : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_SettingsMenu", "Node", false, false);
		
		inst->AddMember(0xe59, nullptr, 0);
		inst->AddMember(0xe5a, nullptr, 0);
		inst->AddMember(0xe5b, nullptr, 0);
		inst->AddMember(0xe5c, nullptr, 0);
		inst->AddMember(0xe5d, nullptr, 0);
		inst->AddMember(0xe5e, nullptr, 0);
		inst->AddMember(0xe5f, nullptr, 0);
		inst->AddMember(0xc39, nullptr, 0);
		inst->AddMember(0xe60, nullptr, 0);
		inst->AddMember(0xc3b, nullptr, 0);
		inst->AddMember(0xe61, nullptr, 0);
		inst->AddMember(0xe62, nullptr, 0);
		inst->AddMember(0xe63, nullptr, 0);
		inst->AddMember(0xc30, nullptr, 0);
		inst->AddMember(0xc31, nullptr, 0);
		inst->AddMember(0xc32, nullptr, 0);
		inst->AddMember(0xc2c, nullptr, 0);
		inst->AddMember(0xc2d, nullptr, 0);
		inst->AddMember(0xe64, nullptr, 0);
		inst->AddMember(0xe65, nullptr, 0);
		inst->AddMember(0xe66, nullptr, 0);
		inst->AddMember(0xe67, nullptr, 0);
		inst->AddMember(0xe68, nullptr, 0);
		inst->AddMember(0xe69, nullptr, 0);
		inst->AddMember(0xe6a, nullptr, 0);
		inst->AddMember(0xe6b, nullptr, 0);
		inst->AddMember(0xe6c, nullptr, 0);
		inst->AddMember(0xe6d, nullptr, 0);
		inst->AddMember(0xe6e, nullptr, 0);
		inst->AddMember(0xe6f, nullptr, 0);
		inst->AddMember(0xe70, nullptr, 0);
		inst->AddMember(0xe71, nullptr, 0);
		inst->AddMember(0xe72, nullptr, 0);
		inst->AddMember(0xe73, nullptr, 0);
		inst->AddMember(0xe74, nullptr, 0);
		inst->AddMember(0xe75, nullptr, 0);
		inst->AddMember(0xe76, nullptr, 0);
		inst->AddMember(0xe77, (char*)"false", 0);
		inst->AddMember(0xe78, (char*)"28", 0);
		inst->AddMember(0xe79, nullptr, 0);
		inst->AddMember(0xe7a, nullptr, 0);
		inst->AddMember(0xc3c, nullptr, 0);
		inst->AddMember(0xe7b, nullptr, 0);
		inst->AddMember(0xe7c, (char*)"4", 0);
		inst->AddMember(0xe7d, (char*)"8", 0);
		inst->AddMember(0xe7e, nullptr, 0);
		inst->AddMember(0xe7f, nullptr, 0);
		inst->AddMember(0xe80, nullptr, 0);
		inst->AddMember(0xe81, nullptr, 0);
		inst->AddMember(0xe82, nullptr, 0);
		inst->AddMember(0xe83, (char*)"false", 0);
		inst->AddMember(0xe84, (char*)"-1", 0);
		inst->AddMember(0xe85, nullptr, 0);
		inst->AddMember(0xe86, (char*)"0", 0);
		inst->AddMember(0xe87, (char*)"0", 0);
		inst->AddMember(0xe88, (char*)"0", 0);
		inst->AddMember(0xe89, (char*)"0", 0);
		inst->AddMember(0xe8a, (char*)"0", 0);
		inst->AddMember(0xe8b, (char*)"0", 0);
		inst->AddMember(0xe8c, (char*)"0", 0);
		inst->AddMember(0xe8d, (char*)"0", 0);
		inst->AddMember(0xe8e, (char*)"0", 0);
		inst->AddMember(0xe8f, (char*)"0", 0);
		inst->AddMember(0xe90, (char*)"0", 0);
		inst->AddMember(0xe91, (char*)"0", 0);
		inst->AddMember(0xe92, (char*)"0", 0);
		inst->AddMember(0xe93, (char*)"0", 0);
		inst->AddMember(0xe94, (char*)"0", 0);
		inst->AddMember(0xe95, (char*)"0", 0);
		inst->AddMember(0xe96, (char*)"0", 0);
		inst->AddMember(0xe97, (char*)"0", 0);
		inst->AddMember(0xe98, (char*)"0", 0);
		inst->AddMember(0xe99, (char*)"0", 0);
		inst->AddMember(0xe9a, (char*)"0", 0);
		inst->AddMember(0xe9b, (char*)"0", 0);
		inst->AddMember(0xe9c, (char*)"0", 0);
		inst->AddMember(0xc4b, (char*)"114.000000", 0);
		inst->AddMember(0xc4d, (char*)"27.000000", 0);
		inst->AddMember(0x84d, nullptr, 0);
		//	TODO: unported 24 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_SettingsMenu::Create();