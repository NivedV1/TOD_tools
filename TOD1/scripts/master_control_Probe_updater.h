class master_control_Probe_updater : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_Probe_updater", "Node", false, false);
		
		inst->AddMember(0xcc5, nullptr, 0);
		inst->AddMember(0xcc6, nullptr, 0);
		inst->AddMember(0xcc7, nullptr, 0);
		inst->AddMember(0xcc8, nullptr, 0);
		inst->AddMember(0xcc9, nullptr, 0);
		inst->AddMember(0xcca, nullptr, 0);
		inst->AddMember(0xccb, nullptr, 0);
		//	TODO: unported 5 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_Probe_updater::Create();