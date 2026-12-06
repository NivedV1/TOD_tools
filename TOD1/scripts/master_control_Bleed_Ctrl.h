class master_control_Bleed_Ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_Bleed_Ctrl", "Node", false, false);
		
		inst->AddMember(0xdcb, nullptr, 0);
		inst->AddMember(0xdcc, nullptr, 0);
		inst->AddMember(0xdcd, nullptr, 0);
		inst->AddMember(0xdce, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_Bleed_Ctrl::Create();