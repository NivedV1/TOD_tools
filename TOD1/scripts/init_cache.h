class init_cache : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("init_cache", "Node", false, false);
		
		inst->AddMember(0x5a3, nullptr, 0);
		inst->AddMember(0xc54, nullptr, 0);
		inst->AddMember(0xb68, nullptr, 0);
		inst->AddMember(0x11b4, nullptr, 0);
		inst->AddMember(0x11b5, nullptr, 0);
		inst->AddMember(0xde0, (char*)"false", 0);
		inst->AddMember(0xc53, nullptr, 0);
		//	TODO: unported 5 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

init_cache::Create();