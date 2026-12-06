class HUD_on_foot_root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_on_foot_root", "Node", false, false);
		
		inst->AddMember(0x879, nullptr, 0);
		inst->AddMember(0xb4c, nullptr, 0);
		inst->AddMember(0xe51, nullptr, 0);
		inst->AddMember(0xcbf, nullptr, 0);
		inst->AddMember(0xbed, nullptr, 0);
		inst->AddMember(0x87b, nullptr, 0);
		inst->AddMember(0xa79, nullptr, 0);
		inst->AddMember(0xf45, nullptr, 0);
		inst->AddMember(0xf46, nullptr, 0);
		inst->AddMember(0xf47, nullptr, 0);
		inst->AddMember(0xf48, nullptr, 0);
		inst->AddMember(0xf49, nullptr, 0);
		inst->AddMember(0xb3f, nullptr, 0);
		inst->AddMember(0xf4a, nullptr, 0);
		inst->AddMember(0xf4b, nullptr, 0);
		inst->AddMember(0xf4c, nullptr, 0);
		inst->AddMember(0xf4d, nullptr, 0);
		inst->AddMember(0xf4e, nullptr, 0);
		inst->AddMember(0xf4f, nullptr, 0);
		inst->AddMember(0xf50, nullptr, 0);
		inst->AddMember(0xf51, nullptr, 0);
		inst->AddMember(0xf52, nullptr, 0);
		inst->AddMember(0xf53, nullptr, 0);
		inst->AddMember(0xf54, nullptr, 0);
		inst->AddMember(0xf55, nullptr, 0);
		inst->AddMember(0xf56, nullptr, 0);
		inst->AddMember(0xf57, nullptr, 0);
		inst->AddMember(0xf58, nullptr, 0);
		inst->AddMember(0xf59, nullptr, 0);
		inst->AddMember(0xf5a, nullptr, 0);
		//	TODO: unported 15 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_on_foot_root::Create();