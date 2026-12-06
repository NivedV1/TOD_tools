class character_sound_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_sound_ctrl", "Node", false, false);
		
		inst->AddMember(0x156e, (char*)"0", 0);
		inst->AddMember(0x156f, nullptr, 0);
		inst->AddMember(0x1570, nullptr, 0);
		inst->AddMember(0x1571, (char*)"0", 0);
		inst->AddMember(0x1572, (char*)"5", 0);
		inst->AddMember(0x1573, nullptr, 0);
		inst->AddMember(0x1574, nullptr, 0);
		inst->AddMember(0x1575, nullptr, 0);
		inst->AddMember(0x1576, (char*)"2", 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x1577, nullptr, 0);
		inst->AddMember(0x1578, nullptr, 0);
		inst->AddMember(0x1579, nullptr, 0);
		inst->AddMember(0x157a, nullptr, 0);
		//	TODO: unported 34 method handler(s) and 27 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_sound_ctrl::Create();