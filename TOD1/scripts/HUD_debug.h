class HUD_debug : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_debug", "Node", false, false);
		
		inst->AddMember(0x1087, (char*)"true", 0);
		inst->AddMember(0x1088, (char*)"true", 0);
		inst->AddMember(0x1089, (char*)"true", 0);
		inst->AddMember(0x108a, nullptr, 0);
		inst->AddMember(0x108b, nullptr, 0);
		inst->AddMember(0x108c, nullptr, 0);
		//	TODO: unported 5 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_debug::Create();