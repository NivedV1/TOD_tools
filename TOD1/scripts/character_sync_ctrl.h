class character_sync_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_sync_ctrl", "Node", false, false);
		
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0xad5, nullptr, 0);
		inst->AddMember(0x1554, (char*)"false", 0);
		//	TODO: unported 1 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_sync_ctrl::Create();