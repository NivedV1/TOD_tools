class master_control_collision_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_collision_ctrl", "Node", false, false);
		
		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0xd63, (char*)"15.000000", 0);
		inst->AddMember(0xd64, (char*)"20.000000", 0);
		inst->AddMember(0xd65, (char*)"0.130000", 0);
		inst->AddMember(0xd66, (char*)"388.000000", 0);
		inst->AddMember(0x674, (char*)"false", 0);
		//	TODO: unported 1 method handler(s) and 45 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_collision_ctrl::Create();