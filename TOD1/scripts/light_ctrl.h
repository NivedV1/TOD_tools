class light_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("light_ctrl", "Node", false, false);
		
		inst->AddMember(0x11ae, (char*)"0.500000", 0);
		inst->AddMember(0x11af, (char*)"1.000000", 0);
		inst->AddMember(0x11b0, (char*)"false", 0);
		//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

light_ctrl::Create();