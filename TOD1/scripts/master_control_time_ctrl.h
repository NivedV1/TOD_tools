class master_control_time_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_time_ctrl", "Node", false, false);
		
		inst->AddMember(0xbca, (char*)"0.150000", 0);
		inst->AddMember(0xbcb, (char*)"1.000000", 0);
		inst->AddMember(0xbcc, nullptr, 0);
		//	TODO: unported 14 method handler(s) and 13 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_time_ctrl::Create();