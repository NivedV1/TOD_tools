class HUD_combo_total_score_bar : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_combo_total_score_bar", "Node", false, false);
		
		inst->AddMember(0x108e, nullptr, 0);
		inst->AddMember(0x108f, nullptr, 0);
		inst->AddMember(0x1090, nullptr, 0);
		inst->AddMember(0xf44, nullptr, 0);
		inst->AddMember(0x1091, nullptr, 0);
		inst->AddMember(0x8af, nullptr, 0);
		inst->AddMember(0x1092, nullptr, 0);
		inst->AddMember(0x8b0, nullptr, 0);
		inst->AddMember(0x1093, nullptr, 0);
		inst->AddMember(0x1094, nullptr, 0);
		inst->AddMember(0xf42, nullptr, 0);
		inst->AddMember(0xf43, nullptr, 0);
		//	TODO: unported 14 method handler(s) and 15 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_combo_total_score_bar::Create();