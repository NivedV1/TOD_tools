class character_goodie_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_goodie_ctrl", "Node", false, false);
		
		inst->AddMember(0x5be, (char*)"false", 0);
		inst->AddMember(0x6ad, nullptr, 0);
		inst->AddMember(0xb50, nullptr, 0);
		inst->AddMember(0xb4f, nullptr, 0);
		inst->AddMember(0x1669, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x166a, nullptr, 0);
		inst->AddMember(0xd67, nullptr, 0);
		//	TODO: unported 7 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_goodie_ctrl::Create();