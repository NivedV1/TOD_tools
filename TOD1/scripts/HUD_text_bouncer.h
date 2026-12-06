class HUD_text_bouncer : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_text_bouncer", "Node", false, false);
		
		inst->AddMember(0xcb5, nullptr, 0);
		inst->AddMember(0xe48, nullptr, 0);
		//	TODO: unported 5 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_text_bouncer::Create();