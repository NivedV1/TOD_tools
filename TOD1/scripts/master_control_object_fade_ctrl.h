class master_control_object_fade_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_object_fade_ctrl", "Node", false, false);
		
		inst->AddMember(0xf6, (char*)"false", 0);
		inst->AddMember(0xcdc, nullptr, 0);
		inst->AddMember(0xcdd, nullptr, 0);
		inst->AddMember(0xcde, nullptr, 0);
		inst->AddMember(0xb29, nullptr, 0);
		//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_object_fade_ctrl::Create();