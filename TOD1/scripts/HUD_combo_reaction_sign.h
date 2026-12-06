class HUD_combo_reaction_sign : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_combo_reaction_sign", "Node", false, false);
		
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x10a7, nullptr, 0);
		inst->AddMember(0x10a8, nullptr, 0);
		inst->AddMember(0x10a9, nullptr, 0);
		inst->AddMember(0x10aa, nullptr, 0);
		//	TODO: unported 8 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_combo_reaction_sign::Create();