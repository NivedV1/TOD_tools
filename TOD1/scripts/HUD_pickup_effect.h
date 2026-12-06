class HUD_pickup_effect : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_pickup_effect", "Node", false, false);
		
		inst->AddMember(0xf12, nullptr, 0);
		inst->AddMember(0xf13, nullptr, 0);
		inst->AddMember(0xf14, nullptr, 0);
		inst->AddMember(0xf15, nullptr, 0);
		inst->AddMember(0xf16, nullptr, 0);
		inst->AddMember(0xf17, nullptr, 0);
		inst->AddMember(0xf18, nullptr, 0);
		inst->AddMember(0xf19, nullptr, 0);
		inst->AddMember(0xf1a, nullptr, 0);
		inst->AddMember(0xf1b, nullptr, 0);
		inst->AddMember(0xf1c, nullptr, 0);
		inst->AddMember(0xf1d, nullptr, 0);
		//	TODO: unported 4 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_pickup_effect::Create();