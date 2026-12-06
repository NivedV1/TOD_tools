class damage_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("damage_ctrl", "Node", false, false);
		
		inst->AddMember(0x6f2, nullptr, 0);
		inst->AddMember(0x6f3, nullptr, 0);
		inst->AddMember(0x6f4, nullptr, 0);
		inst->AddMember(0x645, nullptr, 0);
		inst->AddMember(0x6a5, nullptr, 0);
		inst->AddMember(0x6f5, nullptr, 0);
		inst->AddMember(0x6f6, (char*)"1.300000", 0);
		inst->AddMember(0x642, nullptr, 0);
		inst->AddMember(0x643, nullptr, 0);
		inst->AddMember(0x644, (char*)"9", 0);
		inst->AddMember(0x6f7, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x6f8, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x6f9, nullptr, 0);
		//	TODO: unported 13 method handler(s) and 36 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

damage_ctrl::Create();