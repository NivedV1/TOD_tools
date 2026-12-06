class master_control_rewind_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_rewind_ctrl", "Node", false, false);
		
		inst->AddMember(0xc5e, (char*)"false", 0);
		//	TODO: unported 6 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_rewind_ctrl::Create();