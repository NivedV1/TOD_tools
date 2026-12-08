class database_animslot : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_animslot", "MotionAnimSlot", false, false);
		
		inst->AddMember(0x14b9, (char*)"0.000000", 0);
		inst->AddMember(0x14ba, (char*)"0", 0);
		inst->AddMember(0x14bb, nullptr, 0);
		inst->AddMember(0x14bc, nullptr, 0);
		inst->AddMember(0x14bd, (char*)"0.000000", 0);
		inst->AddMember(0x14be, (char*)"0.000000", 0);
		inst->AddMember(0x14bf, (char*)"0.000000", 0);
		inst->AddMember(0x14c0, (char*)"0.000000", 0);
		inst->AddMember(0x14c1, nullptr, 0);
		inst->AddMember(0x14c2, nullptr, 0);
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x83, nullptr, 0);
		inst->AddMember(0x1355, (char*)"5", 0);
		inst->AddMember(0x1349, (char*)"0", 0);
		inst->AddMember(0x14c3, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_animslot::Create();