class HUD_objective : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_objective", "Node", false, false);
		
		inst->AddMember(0xcc1, nullptr, 0);
		inst->AddMember(0xcc2, nullptr, 0);
		inst->AddMember(0xf60, nullptr, 0);
		inst->AddMember(0xf61, nullptr, 0);
		inst->AddMember(0xf62, nullptr, 0);
		inst->AddMember(0xf63, nullptr, 0);
		inst->AddMember(0xf64, nullptr, 0);
		inst->AddMember(0xf65, nullptr, 0);
		inst->AddMember(0xf66, nullptr, 0);
		inst->AddMember(0xf67, nullptr, 0);
		inst->AddMember(0xf68, nullptr, 0);
		inst->AddMember(0x882, nullptr, 0);
		inst->AddMember(0xf69, nullptr, 0);
		//	TODO: unported 7 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_objective::Create();