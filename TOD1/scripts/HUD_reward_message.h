class HUD_reward_message : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_reward_message", "Node", false, false);
		
		inst->AddMember(0xec5, nullptr, 0);
		inst->AddMember(0xec6, nullptr, 0);
		inst->AddMember(0xec7, nullptr, 0);
		inst->AddMember(0xec8, nullptr, 0);
		inst->AddMember(0xec9, nullptr, 0);
		inst->AddMember(0xeca, nullptr, 0);
		inst->AddMember(0x882, nullptr, 0);
		inst->AddMember(0xecb, nullptr, 0);
		inst->AddMember(0xecc, nullptr, 0);
		inst->AddMember(0x7ea, (char*)"true", 0);
		//	TODO: unported 10 method handler(s) and 23 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_reward_message::Create();