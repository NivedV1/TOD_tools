class master_control_resource_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_resource_ctrl", "Node", false, false);
		
		inst->AddMember(0xc7e, (char*)"false", 0);
		inst->AddMember(0x940, (char*)"false", 0);
		inst->AddMember(0xa13, nullptr, 0);
		inst->AddMember(0xa83, nullptr, 0);
		inst->AddMember(0x8e2, nullptr, 0);
		inst->AddMember(0xc7f, nullptr, 0);
		inst->AddMember(0xc80, nullptr, 0);
		inst->AddMember(0xc75, (char*)"true", 0);
		//	TODO: unported 18 method handler(s) and 13 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_resource_ctrl::Create();