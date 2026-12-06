class master_control_delayed_message_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_delayed_message_ctrl", "Node", false, false);
		
		inst->AddMember(0xd5c, nullptr, 0);
		inst->AddMember(0xf6, (char*)"false", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//	TODO: unported 7 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_delayed_message_ctrl::Create();