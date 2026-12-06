class GFX_controller : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("GFX_controller", "Node", false, false);
		
		inst->AddMember(0x11c8, (char*)"1.000000", 0);
		inst->AddMember(0x11c9, (char*)"1.000000", 0);
		inst->AddMember(0x11ca, (char*)"0.000000", 0);
		inst->AddMember(0x11cb, nullptr, 0);
		inst->AddMember(0x11cc, nullptr, 0);
		inst->AddMember(0x11cd, nullptr, 0);
		inst->AddMember(0x11ce, nullptr, 0);
		inst->AddMember(0x11cf, nullptr, 0);
		inst->AddMember(0x11d0, nullptr, 0);
		inst->AddMember(0x11d1, nullptr, 0);
		inst->AddMember(0x11d2, (char*)"1.000000", 0);
		inst->AddMember(0x11d3, (char*)"0.000000", 0);
		inst->AddMember(0x11d4, (char*)"0.000000", 0);
		inst->AddMember(0x11d5, (char*)"0.000000", 0);
		inst->AddMember(0x11d6, (char*)"-1.000000", 0);
		inst->AddMember(0x11d7, nullptr, 0);
		inst->AddMember(0x11d8, (char*)"1.000000", 0);
		inst->AddMember(0x11d9, (char*)"0.000000", 0);
		inst->AddMember(0x11da, (char*)"0.000000", 0);
		inst->AddMember(0x11db, (char*)"0.000000", 0);
		inst->AddMember(0x11dc, (char*)"-1.000000", 0);
		inst->AddMember(0x11dd, (char*)"0.150000", 0);
		inst->AddMember(0x11de, (char*)"0.000000", 0);
		inst->AddMember(0x11df, (char*)"0.000000", 0);
		inst->AddMember(0x11e0, (char*)"0.150000", 0);
		inst->AddMember(0x11e1, (char*)"-1.000000", 0);
		inst->AddMember(0x11e2, nullptr, 0);
		inst->AddMember(0x11e3, nullptr, 0);
		inst->AddMember(0x11e4, nullptr, 0);
		inst->AddMember(0x11e5, nullptr, 0);
		inst->AddMember(0x11e6, nullptr, 0);
		inst->AddMember(0xcbb, (char*)"false", 0);
		inst->AddMember(0xeee, nullptr, 0);
		inst->AddMember(0xeef, nullptr, 0);
		inst->AddMember(0x11e7, nullptr, 0);
		inst->AddMember(0x11e8, nullptr, 0);
		inst->AddMember(0x11e9, nullptr, 0);
		inst->AddMember(0xef0, nullptr, 0);
		inst->AddMember(0xef1, nullptr, 0);
		inst->AddMember(0x11ea, nullptr, 0);
		inst->AddMember(0x11eb, nullptr, 0);
		inst->AddMember(0x11ec, nullptr, 0);
		inst->AddMember(0xef2, nullptr, 0);
		inst->AddMember(0xef3, nullptr, 0);
		inst->AddMember(0x11ed, nullptr, 0);
		inst->AddMember(0x11ee, nullptr, 0);
		inst->AddMember(0x11ef, nullptr, 0);
		inst->AddMember(0xcbd, nullptr, 0);
		inst->AddMember(0xef4, nullptr, 0);
		inst->AddMember(0xcbe, nullptr, 0);
		inst->AddMember(0xef5, nullptr, 0);
		//	TODO: unported 21 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

GFX_controller::Create();