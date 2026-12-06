class character_action_ctrl_monitor : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_action_ctrl_monitor", "Node", false, false);
		
		inst->AddMember(0x16a7, nullptr, 0);
		inst->AddMember(0x16a8, nullptr, 0);
		inst->AddMember(0x16a9, nullptr, 0);
		inst->AddMember(0x16aa, nullptr, 0);
		inst->AddMember(0x16ab, nullptr, 0);
		inst->AddMember(0x165a, nullptr, 0);
		inst->AddMember(0x16ac, nullptr, 0);
		inst->AddMember(0x16ad, nullptr, 0);
		inst->AddMember(0x16ae, nullptr, 0);
		inst->AddMember(0x16af, nullptr, 0);
		inst->AddMember(0x16b0, nullptr, 0);
		inst->AddMember(0x16b1, nullptr, 0);
		inst->AddMember(0x16b2, nullptr, 0);
		inst->AddMember(0x16b3, nullptr, 0);
		inst->AddMember(0x16b4, nullptr, 0);
		inst->AddMember(0x166d, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		//	TODO: unported 12 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_action_ctrl_monitor::Create();