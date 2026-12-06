class Combo_Ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Combo_Ctrl", "Node", false, false);
		
		inst->AddMember(0x862, nullptr, 0);
		inst->AddMember(0x10a6, nullptr, 0);
		inst->AddMember(0x8ad, nullptr, 0);
		inst->AddMember(0x8b1, nullptr, 0);
		inst->AddMember(0x5bd, nullptr, 0);
		inst->AddMember(0x10c6, nullptr, 0);
		inst->AddMember(0x14cf, nullptr, 0);
		inst->AddMember(0xb3e, nullptr, 0);
		inst->AddMember(0x14d7, nullptr, 0);
		inst->AddMember(0xb48, nullptr, 0);
		inst->AddMember(0x14d8, nullptr, 0);
		inst->AddMember(0xb49, nullptr, 0);
		inst->AddMember(0xb54, nullptr, 0);
		inst->AddMember(0x14d4, nullptr, 0);
		inst->AddMember(0x14d2, nullptr, 0);
		inst->AddMember(0x14d1, nullptr, 0);
		inst->AddMember(0x11a1, nullptr, 0);
		inst->AddMember(0x14d3, nullptr, 0);
		inst->AddMember(0x7dd, nullptr, 0);
		inst->AddMember(0x14d6, nullptr, 0);
		inst->AddMember(0x14d5, nullptr, 0);
		inst->AddMember(0x14d9, nullptr, 0);
		inst->AddMember(0x14da, nullptr, 0);
		inst->AddMember(0x14db, nullptr, 0);
		inst->AddMember(0x14dc, nullptr, 0);
		inst->AddMember(0x14dd, nullptr, 0);
		inst->AddMember(0x14de, nullptr, 0);
		inst->AddMember(0x14df, nullptr, 0);
		inst->AddMember(0x14e0, nullptr, 0);
		inst->AddMember(0x14e1, nullptr, 0);
		inst->AddMember(0xeeb, nullptr, 0);
		inst->AddMember(0x14e2, nullptr, 0);
		inst->AddMember(0x14e3, nullptr, 0);
		inst->AddMember(0x14e4, nullptr, 0);
		inst->AddMember(0x14d0, nullptr, 0);
		inst->AddMember(0xbcf, nullptr, 0);
		inst->AddMember(0x14e5, nullptr, 0);
		inst->AddMember(0x14e6, nullptr, 0);
		inst->AddMember(0x14e7, nullptr, 0);
		inst->AddMember(0x14e8, nullptr, 0);
		inst->AddMember(0x14e9, nullptr, 0);
		inst->AddMember(0xb52, nullptr, 0);
		inst->AddMember(0x14ea, nullptr, 0);
		inst->AddMember(0x14eb, nullptr, 0);
		inst->AddMember(0xb53, nullptr, 0);
		inst->AddMember(0x14ec, nullptr, 0);
		inst->AddMember(0x14ed, nullptr, 0);
		inst->AddMember(0x11a2, nullptr, 0);
		inst->AddMember(0x14ee, nullptr, 0);
		inst->AddMember(0x14ef, (char*)"2", 0);
		inst->AddMember(0x14f0, (char*)"3", 0);
		inst->AddMember(0x14f1, (char*)"4", 0);
		inst->AddMember(0x14f2, (char*)"5", 0);
		inst->AddMember(0x14f3, nullptr, 0);
		inst->AddMember(0x14f4, (char*)"false", 0);
		//	TODO: unported 20 method handler(s) and 15 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Combo_Ctrl::Create();