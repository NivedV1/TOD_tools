class destructable_object_placeholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("destructable_object_placeholder", "HavocPlaceHolder", false, false);
		
		inst->AddMember(0x373, (char*)"9", 0);
		inst->AddMember(0x36e, (char*)"3", 0);
		inst->AddMember(0xab2, nullptr, 0);
		inst->AddMember(0x371, nullptr, 0);
		inst->AddMember(0x853, nullptr, 0);
		inst->AddMember(0xab3, nullptr, 0);
		inst->AddMember(0x288, nullptr, 0);
		inst->AddMember(0x287, nullptr, 0);
		inst->AddMember(0xab4, nullptr, 0);
		inst->AddMember(0xab5, (char*)"-1", 0);
		inst->AddMember(0xab6, nullptr, 0);
		inst->AddMember(0xa9a, (char*)"false", 0);
		//	TODO: unported 18 method handler(s) and 24 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

destructable_object_placeholder::Create();