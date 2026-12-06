class default_prop : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("default_prop", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"10", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0xa73, nullptr, 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0x11c0, (char*)"false", 0);
		inst->AddMember(0xa4d, nullptr, 0);
		//	TODO: unported 7 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_prop::Create();