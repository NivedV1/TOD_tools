class HUD_tutorial : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_tutorial", "Node", false, false);
		
		inst->AddMember(0xca8, nullptr, 0);
		inst->AddMember(0xe38, nullptr, 0);
		inst->AddMember(0xca9, nullptr, 0);
		inst->AddMember(0xcaa, nullptr, 0);
		inst->AddMember(0xcab, nullptr, 0);
		inst->AddMember(0xcac, nullptr, 0);
		inst->AddMember(0xcad, nullptr, 0);
		inst->AddMember(0xcae, nullptr, 0);
		inst->AddMember(0xcaf, nullptr, 0);
		inst->AddMember(0xcb0, nullptr, 0);
		inst->AddMember(0xcb1, nullptr, 0);
		inst->AddMember(0xcb2, nullptr, 0);
		inst->AddMember(0xe39, (char*)"false", 0);
		inst->AddMember(0x882, nullptr, 0);
		inst->AddMember(0xe3a, nullptr, 0);
		inst->AddMember(0xe3b, nullptr, 0);
		inst->AddMember(0xcb3, (char*)"0.200000", 0);
		inst->AddMember(0xe3c, nullptr, 0);
		inst->AddMember(0xe3d, nullptr, 0);
		inst->AddMember(0xe3e, nullptr, 0);
		inst->AddMember(0xe3f, nullptr, 0);
		inst->AddMember(0xe40, nullptr, 0);
		inst->AddMember(0xe41, nullptr, 0);
		inst->AddMember(0xe42, (char*)"0", 0);
		inst->AddMember(0xe43, nullptr, 0);
		inst->AddMember(0xe44, nullptr, 0);
		inst->AddMember(0xe45, nullptr, 0);
		inst->AddMember(0xe46, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		//	TODO: unported 21 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_tutorial::Create();