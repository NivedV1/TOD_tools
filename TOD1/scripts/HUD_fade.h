class HUD_fade : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_fade", "Node", false, false);
		
		inst->AddMember(0x107c, nullptr, 0);
		inst->AddMember(0x107d, nullptr, 0);
		inst->AddMember(0x107e, nullptr, 0);
		inst->AddMember(0x936, nullptr, 0);
		inst->AddMember(0x107f, nullptr, 0);
		//	TODO: unported 8 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_fade::Create();