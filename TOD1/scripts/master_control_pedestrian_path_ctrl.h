class master_control_pedestrian_path_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_pedestrian_path_ctrl", "Node", false, false);
		
		inst->AddMember(0xccc, nullptr, 0);
		inst->AddMember(0xccd, nullptr, 0);
		inst->AddMember(0xcce, nullptr, 0);
		inst->AddMember(0xccf, nullptr, 0);
		inst->AddMember(0xcd0, nullptr, 0);
		inst->AddMember(0xcd1, nullptr, 0);
		inst->AddMember(0xcd2, (char*)"true", 0);
		inst->AddMember(0xcd3, (char*)"-1", 0);
		inst->AddMember(0xae8, (char*)"0", 0);
		inst->AddMember(0xcd4, (char*)"6", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//	TODO: unported 13 method handler(s) and 34 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_pedestrian_path_ctrl::Create();