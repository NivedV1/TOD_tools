class camera_system : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("camera_system", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"15", 0);
		inst->AddMember(0xbee, nullptr, 0);
		inst->AddMember(0xbeb, nullptr, 0);
		inst->AddMember(0x16c3, nullptr, 0);
		inst->AddMember(0x7aa, nullptr, 0);
		inst->AddMember(0x16c4, nullptr, 0);
		inst->AddMember(0x16c5, nullptr, 0);
		inst->AddMember(0x16c6, nullptr, 0);
		inst->AddMember(0x7ac, nullptr, 0);
		inst->AddMember(0x15fc, nullptr, 0);
		inst->AddMember(0x16c7, nullptr, 0);
		inst->AddMember(0x16c8, nullptr, 0);
		inst->AddMember(0x641, (char*)"1.000000", 0);
		inst->AddMember(0x16c9, nullptr, 0);
		inst->AddMember(0x1567, nullptr, 0);
		inst->AddMember(0x1685, nullptr, 0);
		inst->AddMember(0x785, (char*)"false", 0);
		inst->AddMember(0x16ca, (char*)"false", 0);
		inst->AddMember(0x7ab, (char*)"0", 0);
		inst->AddMember(0x15fd, (char*)"0", 0);
		inst->AddMember(0x15f9, nullptr, 0);
		inst->AddMember(0x786, nullptr, 0);
		inst->AddMember(0x16cb, nullptr, 0);
		inst->AddMember(0x16cc, nullptr, 0);
		inst->AddMember(0x16cd, nullptr, 0);
		inst->AddMember(0x16ce, nullptr, 0);
		inst->AddMember(0x16cf, nullptr, 0);
		inst->AddMember(0xbea, nullptr, 0);
		inst->AddMember(0x16d0, nullptr, 0);
		inst->AddMember(0x16d1, nullptr, 0);
		inst->AddMember(0x94a, nullptr, 0);
		inst->AddMember(0x16d2, nullptr, 0);
		inst->AddMember(0x16d3, nullptr, 0);
		inst->AddMember(0x16d4, nullptr, 0);
		inst->AddMember(0x7a9, (char*)"true", 0);
		inst->AddMember(0x15f8, (char*)"false", 0);
		inst->AddMember(0x7b3, (char*)"0.100000", 0);
		inst->AddMember(0x7b4, (char*)"7.500000", 0);
		inst->AddMember(0x7b5, (char*)"0.150000", 0);
		inst->AddMember(0x7b6, (char*)"4.000000", 0);
		inst->AddMember(0x7b7, (char*)"4.000000", 0);
		inst->AddMember(0x7b8, (char*)"0.200000", 0);
		inst->AddMember(0x16d5, (char*)"true", 0);
		inst->AddMember(0x16d6, nullptr, 0);
		inst->AddMember(0x16d7, nullptr, 0);
		inst->AddMember(0x16d8, (char*)"false", 0);
		//	TODO: unported 21 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

camera_system::Create();