class goodie_placeholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("goodie_placeholder", "GoodiePlaceHolder", false, false);
		
		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"4", 0);
		inst->AddMember(0xaad, nullptr, 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0xa7f, nullptr, 0);
		inst->AddMember(0xa80, nullptr, 0);
		inst->AddMember(0xaae, (char*)"-1", 0);
		inst->AddMember(0xaaf, (char*)"-1", 0);
		//	TODO: unported 12 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

goodie_placeholder::Create();