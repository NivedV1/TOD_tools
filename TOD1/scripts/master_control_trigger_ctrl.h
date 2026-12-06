class master_control_trigger_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_trigger_ctrl", "Node", false, false);
		
		inst->AddMember(0xbc5, nullptr, 0);
		inst->AddMember(0xbc6, nullptr, 0);
		inst->AddMember(0xbc7, nullptr, 0);
		inst->AddMember(0xbc8, nullptr, 0);
		inst->AddMember(0xbc9, nullptr, 0);
		//	TODO: unported 7 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_trigger_ctrl::Create();