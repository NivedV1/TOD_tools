class HUD_mission : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_mission", "Node", false, false);
		
		inst->AddMember(0x91e, nullptr, 0);
		inst->AddMember(0x920, nullptr, 0);
		inst->AddMember(0x91f, nullptr, 0);
		//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_mission::Create();