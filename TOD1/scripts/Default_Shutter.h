class Default_Shutter : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Default_Shutter", "Node", false, false);
		
		inst->AddMember(0x125b, (char*)"1.000000", 0);
		inst->AddMember(0x125c, (char*)"0", 0);
		inst->AddMember(0x125d, nullptr, 0);
		inst->AddMember(0x125e, (char*)"false", 0);
		//	TODO: unported 2 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Default_Shutter::Create();