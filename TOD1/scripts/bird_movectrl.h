class bird_movectrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("bird_movectrl", "Node", false, false);
		
		inst->AddMember(0xd4d, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x174f, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x1750, (char*)"0.000000", 0);
		inst->AddMember(0xd4f, (char*)"0.000000", 0);
		inst->AddMember(0x1751, (char*)"0.000000", 0);
		inst->AddMember(0x1752, (char*)"0.000000", 0);
		inst->AddMember(0x1753, (char*)"0.000000", 0);
		inst->AddMember(0x174d, (char*)"0", 0);
		inst->AddMember(0x1754, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x986, nullptr, 0);
		inst->AddMember(0x1755, nullptr, 0);
		inst->AddMember(0x75c, nullptr, 0);
		inst->AddMember(0x1756, nullptr, 0);
		//	TODO: unported 15 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

bird_movectrl::Create();