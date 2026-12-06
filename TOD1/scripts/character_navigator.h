class character_navigator : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_navigator", "Node", false, false);
		
		inst->AddMember(0x165c, nullptr, 0);
		inst->AddMember(0xf3, nullptr, 0);
		inst->AddMember(0x15d8, nullptr, 0);
		inst->AddMember(0x8a5, nullptr, 0);
		inst->AddMember(0x165d, (char*)"-1", 0);
		inst->AddMember(0x165e, nullptr, 0);
		inst->AddMember(0x165f, nullptr, 0);
		inst->AddMember(0x1660, (char*)"false", 0);
		inst->AddMember(0x1661, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		//	TODO: unported 13 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_navigator::Create();