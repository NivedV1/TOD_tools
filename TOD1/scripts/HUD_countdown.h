class HUD_countdown : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_countdown", "Node", false, false);
		
		inst->AddMember(0x108d, nullptr, 0);
		//	TODO: unported 6 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_countdown::Create();