class default_mounted_weapon : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("default_mounted_weapon", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"4", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x623, nullptr, 0);
		inst->AddMember(0x125f, nullptr, 0);
		inst->AddMember(0x1260, (char*)"360.000000", 0);
		inst->AddMember(0x1261, (char*)"75.000000", 0);
		inst->AddMember(0x1262, nullptr, 0);
		inst->AddMember(0x1263, (char*)"false", 0);
		inst->AddMember(0x1264, (char*)"10.000000", 0);
		inst->AddMember(0x1265, nullptr, 0);
		inst->AddMember(0xdeb, nullptr, 0);
		inst->AddMember(0x1234, nullptr, 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0xf5b, nullptr, 0);
		inst->AddMember(0x1266, nullptr, 0);
		inst->AddMember(0xa67, nullptr, 0);
		inst->AddMember(0xa77, nullptr, 0);
		inst->AddMember(0x1d9, nullptr, 0);
		inst->AddMember(0xf5d, nullptr, 0);
		inst->AddMember(0xc7c, nullptr, 0);
		inst->AddMember(0xa2c, nullptr, 0);
		inst->AddMember(0x1152, nullptr, 0);
		inst->AddMember(0x111f, nullptr, 0);
		inst->AddMember(0x1153, nullptr, 0);
		inst->AddMember(0x123e, nullptr, 0);
		inst->AddMember(0x1156, nullptr, 0);
		inst->AddMember(0x1267, nullptr, 0);
		inst->AddMember(0x7e9, nullptr, 0);
		inst->AddMember(0x1268, nullptr, 0);
		inst->AddMember(0x1269, nullptr, 0);
		inst->AddMember(0x126a, nullptr, 0);
		inst->AddMember(0x1159, (char*)"false", 0);
		inst->AddMember(0x83b, (char*)"true", 0);
		inst->AddMember(0x126b, nullptr, 0);
		inst->AddMember(0x126c, (char*)"false", 0);
		inst->AddMember(0x126d, nullptr, 0);
		inst->AddMember(0x126e, (char*)"false", 0);
		inst->AddMember(0x126f, (char*)"0", 0);
		//	TODO: unported 18 method handler(s) and 17 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_mounted_weapon::Create();