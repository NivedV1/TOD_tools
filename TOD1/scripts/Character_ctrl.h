class Character_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Character_ctrl", "Node", false, false);
		
		inst->AddMember(0xad0, nullptr, 0);
		inst->AddMember(0xad1, nullptr, 0);
		inst->AddMember(0xad2, nullptr, 0);
		inst->AddMember(0xad3, nullptr, 0);
		inst->AddMember(0x164c, nullptr, 0);
		//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Character_ctrl::Create();