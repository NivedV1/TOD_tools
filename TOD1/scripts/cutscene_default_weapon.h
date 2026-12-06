class cutscene_default_weapon : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("cutscene_default_weapon", "Node", false, false);
		
		inst->AddMember(0x10f2, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x1234, nullptr, 0);
		inst->AddMember(0x6c0, nullptr, 0);
		inst->AddMember(0x1159, (char*)"false", 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0xa77, (char*)"1", 0);
		inst->AddMember(0x123e, nullptr, 0);
		inst->AddMember(0x1156, nullptr, 0);
		inst->AddMember(0x115a, nullptr, 0);
		inst->AddMember(0x123f, nullptr, 0);
		inst->AddMember(0x11bc, nullptr, 0);
		inst->AddMember(0xa67, nullptr, 0);
		inst->AddMember(0xf5d, nullptr, 0);
		inst->AddMember(0xc7c, nullptr, 0);
		inst->AddMember(0xa2c, nullptr, 0);
		inst->AddMember(0x1152, nullptr, 0);
		inst->AddMember(0x111f, nullptr, 0);
		inst->AddMember(0x1153, nullptr, 0);
		//	TODO: unported 4 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

cutscene_default_weapon::Create();