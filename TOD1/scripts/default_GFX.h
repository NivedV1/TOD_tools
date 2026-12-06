class default_GFX : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("default_GFX", "Node", false, false);
		
		inst->AddMember(0x11c8, (char*)"1.000000", 0);
		inst->AddMember(0x11c9, (char*)"1.000000", 0);
		inst->AddMember(0x11ca, (char*)"0.000000", 0);
		inst->AddMember(0x11cc, (char*)"0.000000", 0);
		inst->AddMember(0x11cd, nullptr, 0);
		inst->AddMember(0x11cb, (char*)"2.000000", 0);
		inst->AddMember(0x11ce, (char*)"0.200000", 0);
		inst->AddMember(0x11cf, (char*)"0", 0);
		inst->AddMember(0x11d0, (char*)"0.000000", 0);
		inst->AddMember(0x11d1, (char*)"0", 0);
		inst->AddMember(0x1352, (char*)"1.000000", 0);
		inst->AddMember(0x1353, (char*)"0.500000", 0);
		inst->AddMember(0x1354, (char*)"0.500000", 0);
		//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_GFX::Create();