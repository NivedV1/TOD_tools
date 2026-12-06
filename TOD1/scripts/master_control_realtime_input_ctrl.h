class master_control_realtime_input_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_realtime_input_ctrl", "Node", false, false);
		
		inst->AddMember(0x945, nullptr, 0);
		inst->AddMember(0x8be, nullptr, 0);
		inst->AddMember(0x8d2, nullptr, 0);
		inst->AddMember(0xc81, nullptr, 0);
		inst->AddMember(0xc82, nullptr, 0);
		inst->AddMember(0xc83, nullptr, 0);
		inst->AddMember(0xc84, nullptr, 0);
		inst->AddMember(0xc85, nullptr, 0);
		inst->AddMember(0xc86, nullptr, 0);
		inst->AddMember(0xc87, nullptr, 0);
		inst->AddMember(0xc88, nullptr, 0);
		inst->AddMember(0xc89, nullptr, 0);
		inst->AddMember(0xc8a, nullptr, 0);
		inst->AddMember(0xc8b, nullptr, 0);
		inst->AddMember(0xc8c, nullptr, 0);
		inst->AddMember(0xc8d, nullptr, 0);
		inst->AddMember(0xc8e, nullptr, 0);
		inst->AddMember(0xc8f, nullptr, 0);
		inst->AddMember(0xc90, nullptr, 0);
		inst->AddMember(0xc91, nullptr, 0);
		inst->AddMember(0xc92, nullptr, 0);
		inst->AddMember(0xc93, nullptr, 0);
		inst->AddMember(0xc94, nullptr, 0);
		inst->AddMember(0x947, nullptr, 0);
		inst->AddMember(0xc55, nullptr, 0);
		inst->AddMember(0xc56, nullptr, 0);
		inst->AddMember(0xc95, nullptr, 0);
		inst->AddMember(0xc96, nullptr, 0);
		inst->AddMember(0xc97, nullptr, 0);
		inst->AddMember(0xc98, nullptr, 0);
		inst->AddMember(0xc99, nullptr, 0);
		inst->AddMember(0xc9a, nullptr, 0);
		inst->AddMember(0xc59, nullptr, 0);
		inst->AddMember(0xc57, nullptr, 0);
		inst->AddMember(0xc58, nullptr, 0);
		inst->AddMember(0xc9b, nullptr, 0);
		inst->AddMember(0xc9c, nullptr, 0);
		inst->AddMember(0xc5d, nullptr, 0);
		inst->AddMember(0xc9d, nullptr, 0);
		inst->AddMember(0xc9e, nullptr, 0);
		inst->AddMember(0xc9f, nullptr, 0);
		inst->AddMember(0xca0, nullptr, 0);
		inst->AddMember(0xca1, nullptr, 0);
		inst->AddMember(0xca2, nullptr, 0);
		inst->AddMember(0xca3, nullptr, 0);
		inst->AddMember(0xca4, nullptr, 0);
		inst->AddMember(0x915, (char*)"true", 0);
		inst->AddMember(0xca5, nullptr, 0);
		inst->AddMember(0xca6, nullptr, 0);
		inst->AddMember(0x6c7, (char*)"false", 0);
		inst->AddMember(0xca7, (char*)"false", 0);
		inst->AddMember(0x944, (char*)"false", 0);
		//	TODO: unported 35 method handler(s) and 44 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_realtime_input_ctrl::Create();