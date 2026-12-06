class HUD_combo_meter : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_combo_meter", "Node", false, false);
		
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x1095, nullptr, 0);
		inst->AddMember(0x1096, nullptr, 0);
		inst->AddMember(0x10be, nullptr, 0);
		inst->AddMember(0xcba, nullptr, 0);
		inst->AddMember(0xb3d, nullptr, 0);
		inst->AddMember(0x10bf, nullptr, 0);
		inst->AddMember(0x1098, nullptr, 0);
		inst->AddMember(0x1097, nullptr, 0);
		inst->AddMember(0x862, nullptr, 0);
		inst->AddMember(0x10a5, nullptr, 0);
		inst->AddMember(0x10a3, nullptr, 0);
		inst->AddMember(0x10a4, nullptr, 0);
		inst->AddMember(0x10c0, nullptr, 0);
		inst->AddMember(0x10c1, nullptr, 0);
		inst->AddMember(0x10c2, nullptr, 0);
		inst->AddMember(0x10c3, nullptr, 0);
		inst->AddMember(0x10c4, nullptr, 0);
		inst->AddMember(0x10c5, nullptr, 0);
		//	TODO: unported 16 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_combo_meter::Create();