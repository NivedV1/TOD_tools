class master_control_input_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_input_ctrl", "Node", false, false);
		
		inst->AddMember(0x945, nullptr, 0);
		inst->AddMember(0x8be, nullptr, 0);
		inst->AddMember(0x8d2, nullptr, 0);
		inst->AddMember(0xc81, nullptr, 0);
		inst->AddMember(0xc82, nullptr, 0);
		inst->AddMember(0xc83, nullptr, 0);
		inst->AddMember(0xc84, nullptr, 0);
		inst->AddMember(0xc85, nullptr, 0);
		inst->AddMember(0xc86, nullptr, 0);
		inst->AddMember(0xc88, nullptr, 0);
		inst->AddMember(0xc89, nullptr, 0);
		inst->AddMember(0xd15, nullptr, 0);
		inst->AddMember(0xd16, nullptr, 0);
		inst->AddMember(0xd17, nullptr, 0);
		inst->AddMember(0xd18, nullptr, 0);
		inst->AddMember(0xd19, nullptr, 0);
		inst->AddMember(0xd1a, nullptr, 0);
		inst->AddMember(0xc8a, nullptr, 0);
		inst->AddMember(0xc8b, nullptr, 0);
		inst->AddMember(0xc8c, nullptr, 0);
		inst->AddMember(0xc8d, nullptr, 0);
		inst->AddMember(0xd1b, nullptr, 0);
		inst->AddMember(0xd1c, nullptr, 0);
		inst->AddMember(0xc8e, nullptr, 0);
		inst->AddMember(0xc8f, nullptr, 0);
		inst->AddMember(0xc90, nullptr, 0);
		inst->AddMember(0xc91, nullptr, 0);
		inst->AddMember(0xd1d, nullptr, 0);
		inst->AddMember(0xd1e, nullptr, 0);
		inst->AddMember(0xd1f, nullptr, 0);
		inst->AddMember(0xd20, nullptr, 0);
		inst->AddMember(0x947, nullptr, 0);
		inst->AddMember(0xc94, nullptr, 0);
		inst->AddMember(0xd21, nullptr, 0);
		inst->AddMember(0xd22, nullptr, 0);
		inst->AddMember(0xc92, nullptr, 0);
		inst->AddMember(0xc93, nullptr, 0);
		inst->AddMember(0xd23, nullptr, 0);
		inst->AddMember(0xd24, nullptr, 0);
		inst->AddMember(0xd25, nullptr, 0);
		inst->AddMember(0xd26, nullptr, 0);
		inst->AddMember(0xd27, nullptr, 0);
		inst->AddMember(0xd28, nullptr, 0);
		inst->AddMember(0xc4e, nullptr, 0);
		inst->AddMember(0xc4f, nullptr, 0);
		inst->AddMember(0xd29, nullptr, 0);
		inst->AddMember(0xd2a, nullptr, 0);
		inst->AddMember(0xd2b, nullptr, 0);
		inst->AddMember(0xd2c, nullptr, 0);
		inst->AddMember(0xd2d, nullptr, 0);
		inst->AddMember(0xd2e, nullptr, 0);
		inst->AddMember(0xd2f, nullptr, 0);
		inst->AddMember(0xd30, nullptr, 0);
		inst->AddMember(0xc9d, nullptr, 0);
		inst->AddMember(0xd31, nullptr, 0);
		inst->AddMember(0xd32, nullptr, 0);
		inst->AddMember(0xd33, nullptr, 0);
		inst->AddMember(0xd34, nullptr, 0);
		inst->AddMember(0xd35, nullptr, 0);
		inst->AddMember(0xd36, nullptr, 0);
		inst->AddMember(0xd37, nullptr, 0);
		inst->AddMember(0xd38, nullptr, 0);
		inst->AddMember(0xd39, nullptr, 0);
		inst->AddMember(0xd3a, nullptr, 0);
		inst->AddMember(0xd3b, (char*)"false", 0);
		inst->AddMember(0xd3c, (char*)"false", 0);
		inst->AddMember(0xd3d, nullptr, 0);
		inst->AddMember(0xd3e, nullptr, 0);
		inst->AddMember(0xd3f, nullptr, 0);
		inst->AddMember(0xd40, (char*)"false", 0);
		inst->AddMember(0xd41, (char*)"false", 0);
		inst->AddMember(0xd42, nullptr, 0);
		inst->AddMember(0x946, nullptr, 0);
		inst->AddMember(0xd43, (char*)"false", 0);
		inst->AddMember(0xd44, (char*)"false", 0);
		inst->AddMember(0xd45, (char*)"false", 0);
		inst->AddMember(0x8bf, nullptr, 0);
		inst->AddMember(0xd46, nullptr, 0);
		inst->AddMember(0xd47, nullptr, 0);
		inst->AddMember(0xd48, nullptr, 0);
		inst->AddMember(0xd49, nullptr, 0);
		inst->AddMember(0xd4a, nullptr, 0);
		inst->AddMember(0x8bd, nullptr, 0);
		inst->AddMember(0xd4b, (char*)"false", 0);
		inst->AddMember(0xd4c, nullptr, 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//	TODO: unported 16 method handler(s) and 42 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_input_ctrl::Create();