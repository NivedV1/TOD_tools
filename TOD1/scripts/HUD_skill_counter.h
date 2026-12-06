class HUD_skill_counter : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_skill_counter", "Node", false, false);
		
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0xe49, nullptr, 0);
		inst->AddMember(0xe4a, nullptr, 0);
		inst->AddMember(0xe4b, nullptr, 0);
		inst->AddMember(0xe4c, nullptr, 0);
		inst->AddMember(0xe4d, nullptr, 0);
		//	TODO: unported 6 method handler(s) and 10 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_skill_counter::Create();