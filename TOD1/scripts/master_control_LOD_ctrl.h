class master_control_LOD_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_LOD_ctrl", "Node", false, false);
		
		inst->AddMember(0xce3, (char*)"50.000000", 0);
		inst->AddMember(0xce4, (char*)"50.000000", 0);
		inst->AddMember(0xce5, (char*)"50.000000", 0);
		inst->AddMember(0xce6, (char*)"50.000000", 0);
		inst->AddMember(0xce7, (char*)"50.000000", 0);
		inst->AddMember(0xce8, (char*)"50.000000", 0);
		inst->AddMember(0xce9, (char*)"50.000000", 0);
		inst->AddMember(0xcea, (char*)"50.000000", 0);
		inst->AddMember(0xceb, (char*)"50.000000", 0);
		inst->AddMember(0xcec, (char*)"50.000000", 0);
		inst->AddMember(0xced, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_LOD_ctrl::Create();