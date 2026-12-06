class HUD_SimpleCountdown : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_SimpleCountdown", "Node", false, false);
		
		inst->AddMember(0xe55, nullptr, 0);
		inst->AddMember(0xe56, nullptr, 0);
		inst->AddMember(0xe57, nullptr, 0);
		inst->AddMember(0xe58, nullptr, 0);
		inst->AddMember(0x91a, (char*)"0.000000", 0);
		//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_SimpleCountdown::Create();