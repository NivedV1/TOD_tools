class gotopoint : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("gotopoint", "Node", false, false);
		
		inst->AddMember(0x12c0, (char*)"2.000000", 0);
		inst->AddMember(0x11bb, (char*)"1", 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

gotopoint::Create();