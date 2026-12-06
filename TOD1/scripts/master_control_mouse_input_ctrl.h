class master_control_mouse_input_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_mouse_input_ctrl", "Node", false, false);
		
		inst->AddMember(0xcdf, (char*)"0", 0);
		inst->AddMember(0xce0, (char*)"0", 0);
		inst->AddMember(0xce1, (char*)"0", 0);
		inst->AddMember(0xc50, (char*)"0", 0);
		inst->AddMember(0xc5a, (char*)"0.800000 0.140000 0.000000", 0);
		inst->AddMember(0xc5c, (char*)"1.000000 1.000000 1.000000", 0);
		inst->AddMember(0xc5b, nullptr, 0);
		inst->AddMember(0xce2, (char*)"0", 0);
		//	TODO: unported 4 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_mouse_input_ctrl::Create();