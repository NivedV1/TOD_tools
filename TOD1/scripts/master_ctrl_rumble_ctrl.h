class master_ctrl_rumble_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("master_ctrl_rumble_ctrl", "NodeLogical", false, false);
		
		inst->AddMember(0xbbb, nullptr, 0);
		inst->AddMember(0xbbc, nullptr, 0);
		inst->AddMember(0xbbd, nullptr, 0);
		inst->AddMember(0xbbe, nullptr, 0);
		inst->AddMember(0xbbf, (char*)"9", 0);
		inst->AddMember(0xbc0, (char*)"9", 0);
		//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_ctrl_rumble_ctrl::Create();