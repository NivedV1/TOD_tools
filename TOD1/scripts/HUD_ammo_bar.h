class HUD_ammo_bar : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_ammo_bar", "Node", false, false);
		
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x10d4, nullptr, 0);
		inst->AddMember(0x10d5, nullptr, 0);
		inst->AddMember(0x10d6, nullptr, 0);
		inst->AddMember(0x10d7, nullptr, 0);
		inst->AddMember(0x10d8, nullptr, 0);
		inst->AddMember(0x10d9, nullptr, 0);
		inst->AddMember(0x10da, nullptr, 0);
		inst->AddMember(0x10db, nullptr, 0);
		inst->AddMember(0x10dc, nullptr, 0);
		inst->AddMember(0x10dd, nullptr, 0);
		inst->AddMember(0x10de, nullptr, 0);
		inst->AddMember(0x10df, nullptr, 0);
		inst->AddMember(0xf1f, nullptr, 0);
		inst->AddMember(0x10e0, nullptr, 0);
		inst->AddMember(0x10e1, nullptr, 0);
		inst->AddMember(0x10e2, nullptr, 0);
		inst->AddMember(0xf03, nullptr, 0);
		inst->AddMember(0xf04, nullptr, 0);
		inst->AddMember(0x10e3, nullptr, 0);
		inst->AddMember(0x10e4, nullptr, 0);
		inst->AddMember(0xf1e, nullptr, 0);
		inst->AddMember(0x10e5, nullptr, 0);
		inst->AddMember(0x10e6, nullptr, 0);
		inst->AddMember(0x10e7, nullptr, 0);
		inst->AddMember(0x10e8, nullptr, 0);
		inst->AddMember(0x10e9, nullptr, 0);
		inst->AddMember(0x10ea, nullptr, 0);
		inst->AddMember(0x10eb, nullptr, 0);
		inst->AddMember(0xef9, nullptr, 0);
		inst->AddMember(0x1077, nullptr, 0);
		inst->AddMember(0xefb, nullptr, 0);
		inst->AddMember(0x10ec, nullptr, 0);
		inst->AddMember(0x10ed, nullptr, 0);
		inst->AddMember(0x10ee, nullptr, 0);
		inst->AddMember(0x10ef, nullptr, 0);
		inst->AddMember(0x10f0, nullptr, 0);
		inst->AddMember(0x10f1, nullptr, 0);
		//	TODO: unported 17 method handler(s) and 12 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_ammo_bar::Create();