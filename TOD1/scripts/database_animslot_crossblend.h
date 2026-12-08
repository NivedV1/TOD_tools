class database_animslot_crossblend : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("database_animslot_crossblend", "MotionAnimSlot", false, false);
		
		inst->AddMember(0xa13, (char*)"false", 0);
		inst->AddMember(0x1493, (char*)"1.000000", 0);
		inst->AddMember(0x1494, (char*)"1.000000", 0);
		inst->AddMember(0x1495, (char*)"PlayerAnims", 0);
		inst->AddMember(0x1496, (char*)"-1", 0);
		inst->AddMember(0x1497, (char*)"-1", 0);
		inst->AddMember(0x1498, (char*)"-1", 0);
		inst->AddMember(0x1499, (char*)"-1", 0);
		inst->AddMember(0x149a, (char*)"-1", 0);
		inst->AddMember(0x149b, (char*)"-1", 0);
		inst->AddMember(0x149c, (char*)"-1", 0);
		inst->AddMember(0x149d, (char*)"-1", 0);
		inst->AddMember(0x149e, (char*)"-1", 0);
		inst->AddMember(0x149f, (char*)"-1", 0);
		inst->AddMember(0x14a0, (char*)"-1", 0);
		inst->AddMember(0x14a1, (char*)"-1", 0);
		inst->AddMember(0x14a2, (char*)"-1", 0);
		inst->AddMember(0x14a3, (char*)"-1", 0);
		inst->AddMember(0x14a4, (char*)"-1", 0);
		inst->AddMember(0x14a5, (char*)"-1", 0);
		inst->AddMember(0xa9f, nullptr, 0);
		inst->AddMember(0x14a6, nullptr, 0);
		inst->AddMember(0x14a7, nullptr, 0);
		inst->AddMember(0x14a8, nullptr, 0);
		inst->AddMember(0x14a9, nullptr, 0);
		inst->AddMember(0x14aa, nullptr, 0);
		inst->AddMember(0x14ab, nullptr, 0);
		inst->AddMember(0x14ac, nullptr, 0);
		inst->AddMember(0x14ad, nullptr, 0);
		inst->AddMember(0x14ae, nullptr, 0);
		inst->AddMember(0x14af, nullptr, 0);
		inst->AddMember(0x14b0, nullptr, 0);
		inst->AddMember(0x14b1, nullptr, 0);
		inst->AddMember(0x14b2, nullptr, 0);
		inst->AddMember(0x14b3, nullptr, 0);
		inst->AddMember(0x14b4, nullptr, 0);
		inst->AddMember(0x14b5, nullptr, 0);
		inst->AddMember(0x14b6, nullptr, 0);
		inst->AddMember(0x14b7, nullptr, 0);
		inst->AddMember(0x14b8, nullptr, 0);
		//	TODO: unported 3 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_animslot_crossblend::Create();