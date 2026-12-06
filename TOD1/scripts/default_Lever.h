class default_Lever : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("default_Lever", "Node", false, false);
		
		inst->AddMember(0x127c, (char*)"1.000000", 0);
		inst->AddMember(0x127d, (char*)"150.000000", 0);
		inst->AddMember(0x127e, nullptr, 0);
		inst->AddMember(0x11b1, nullptr, 0);
		inst->AddMember(0x127f, nullptr, 0);
		inst->AddMember(0x1280, nullptr, 0);
		inst->AddMember(0x7e9, nullptr, 0);
		inst->AddMember(0x1281, nullptr, 0);
		inst->AddMember(0x1210, nullptr, 0);
		inst->AddMember(0x1282, nullptr, 0);
		inst->AddMember(0x5b3, (char*)"true", 0);
		inst->AddMember(0x1283, nullptr, 0);
		inst->AddMember(0x1284, nullptr, 0);
		inst->AddMember(0x1285, nullptr, 0);
		//	TODO: unported 4 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_Lever::Create();