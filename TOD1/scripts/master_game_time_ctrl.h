class master_game_time_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_game_time_ctrl", "Node", false, false);
		
		inst->AddMember(0xb67, nullptr, 0);
		inst->AddMember(0xb6b, nullptr, 0);
		inst->AddMember(0xb6c, nullptr, 0);
		inst->AddMember(0xb6d, nullptr, 0);
		inst->AddMember(0xb6e, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_game_time_ctrl::Create();