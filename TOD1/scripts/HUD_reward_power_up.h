class HUD_reward_power_up : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_reward_power_up", "Node", false, false);
		
		inst->AddMember(0xec3, nullptr, 0);
		inst->AddMember(0x882, nullptr, 0);
		inst->AddMember(0xec4, nullptr, 0);
		inst->AddMember(0x7ea, (char*)"true", 0);
		//	TODO: unported 8 method handler(s) and 19 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_reward_power_up::Create();