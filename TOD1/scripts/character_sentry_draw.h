class character_sentry_draw : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_sentry_draw", "Node", false, false);
		
		inst->AddMember(0x157c, nullptr, 0);
		inst->AddMember(0x157d, (char*)"true", 0);
		inst->AddMember(0x157e, (char*)"true", 0);
		inst->AddMember(0x157f, (char*)"true", 0);
		inst->AddMember(0x1580, (char*)"true", 0);
		inst->AddMember(0x1581, (char*)"true", 0);
		//	TODO: unported 3 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_sentry_draw::Create();