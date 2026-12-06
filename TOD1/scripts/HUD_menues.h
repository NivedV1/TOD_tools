class HUD_menues : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_menues", "Node", false, false);
		
		inst->AddMember(0xf6a, nullptr, 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0xf6b, (char*)"0", 0);
		inst->AddMember(0xf6c, (char*)"0", 0);
		//	TODO: unported 4 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_menues::Create();