class HUD_root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_root", "Node", false, false);
		
		inst->AddMember(0xcb9, nullptr, 0);
		inst->AddMember(0x8ad, nullptr, 0);
		inst->AddMember(0x878, nullptr, 0);
		inst->AddMember(0x895, nullptr, 0);
		inst->AddMember(0x948, nullptr, 0);
		inst->AddMember(0xdca, nullptr, 0);
		inst->AddMember(0x916, nullptr, 0);
		inst->AddMember(0x7af, nullptr, 0);
		inst->AddMember(0xcb4, nullptr, 0);
		inst->AddMember(0x7d0, nullptr, 0);
		inst->AddMember(0x7d4, nullptr, 0);
		inst->AddMember(0x86d, nullptr, 0);
		inst->AddMember(0xec1, nullptr, 0);
		inst->AddMember(0x7a7, nullptr, 0);
		inst->AddMember(0xb40, nullptr, 0);
		inst->AddMember(0x8c6, nullptr, 0);
		inst->AddMember(0x7d3, nullptr, 0);
		inst->AddMember(0xec2, nullptr, 0);
		inst->AddMember(0x7d6, nullptr, 0);
		//	TODO: unported 10 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_root::Create();