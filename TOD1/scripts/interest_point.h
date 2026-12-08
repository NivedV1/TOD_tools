class interest_point : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("interest_point", "NodeSpatial", false, false);
		
		inst->AddMember(0x6a6, (char*)"0", 0);
		inst->AddMember(0xb1b, (char*)"2.000000", 0);
		inst->AddMember(0xb1c, nullptr, 0);
		inst->AddMember(0xb1d, (char*)"10.000000", 0);
		//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

interest_point::Create();