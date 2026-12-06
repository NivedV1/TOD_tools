class Goodie_Default : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Goodie_Default", "Node", false, false);
		
		inst->AddMember(0x68a, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x11bc, nullptr, 0);
		inst->AddMember(0x11bd, nullptr, 0);
		inst->AddMember(0x11be, nullptr, 0);
		inst->AddMember(0x11bf, nullptr, 0);
		inst->AddMember(0x11c0, (char*)"false", 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0xa13, nullptr, 0);
		inst->AddMember(0x11c1, nullptr, 0);
		inst->AddMember(0x9d5, nullptr, 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0xa5d, nullptr, 0);
		inst->AddMember(0x10e, nullptr, 0);
		inst->AddMember(0xa5e, nullptr, 0);
		inst->AddMember(0xa5f, nullptr, 0);
		inst->AddMember(0xa60, nullptr, 0);
		inst->AddMember(0xa61, nullptr, 0);
		inst->AddMember(0xa62, nullptr, 0);
		//	TODO: unported 6 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Goodie_Default::Create();