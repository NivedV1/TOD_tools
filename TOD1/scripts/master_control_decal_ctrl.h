class master_control_decal_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_decal_ctrl", "Node", false, false);
		
		inst->AddMember(0xd5d, nullptr, 0);
		inst->AddMember(0xd5e, nullptr, 0);
		inst->AddMember(0xd5f, nullptr, 0);
		inst->AddMember(0xd60, nullptr, 0);
		inst->AddMember(0xd61, nullptr, 0);
		inst->AddMember(0xd62, nullptr, 0);
		//	TODO: unported 5 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_decal_ctrl::Create();