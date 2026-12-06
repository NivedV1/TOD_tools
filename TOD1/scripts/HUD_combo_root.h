class HUD_combo_root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_combo_root", "Node", false, false);
		
		inst->AddMember(0xb3d, nullptr, 0);
		inst->AddMember(0x8ae, nullptr, 0);
		inst->AddMember(0xb41, nullptr, 0);
		inst->AddMember(0x1099, nullptr, 0);
		inst->AddMember(0x109a, nullptr, 0);
		inst->AddMember(0x109b, nullptr, 0);
		inst->AddMember(0x109c, nullptr, 0);
		inst->AddMember(0x109d, nullptr, 0);
		inst->AddMember(0x109e, nullptr, 0);
		inst->AddMember(0x109f, nullptr, 0);
		inst->AddMember(0x882, nullptr, 0);
		inst->AddMember(0x1077, nullptr, 0);
		inst->AddMember(0x10a0, nullptr, 0);
		inst->AddMember(0x10a1, nullptr, 0);
		inst->AddMember(0x10a2, nullptr, 0);
		//	TODO: unported 19 method handler(s) and 16 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_combo_root::Create();