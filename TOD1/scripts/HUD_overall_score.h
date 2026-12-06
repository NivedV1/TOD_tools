class HUD_overall_score : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_overall_score", "Node", false, false);
		
		inst->AddMember(0xf3f, nullptr, 0);
		inst->AddMember(0xf40, nullptr, 0);
		inst->AddMember(0xf41, nullptr, 0);
		inst->AddMember(0xf42, nullptr, 0);
		inst->AddMember(0xf43, nullptr, 0);
		//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_overall_score::Create();