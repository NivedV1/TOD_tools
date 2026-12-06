class camera_basic_ai : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("camera_basic_ai", "Node", false, false);
		
		inst->AddMember(0xbe9, nullptr, 0);
		inst->AddMember(0x949, nullptr, 0);
		inst->AddMember(0xbe8, nullptr, 0);
		inst->AddMember(0x16d0, nullptr, 0);
		inst->AddMember(0x989, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x173f, nullptr, 0);
		inst->AddMember(0x217, (char*)"false", 0);
		inst->AddMember(0x1740, (char*)"2.000000", 0);
		inst->AddMember(0x1741, (char*)"2.000000", 0);
		inst->AddMember(0x1742, (char*)"2.000000", 0);
		inst->AddMember(0x1743, (char*)"0.300000", 0);
		inst->AddMember(0x1744, (char*)"0.300000", 0);
		inst->AddMember(0x1745, nullptr, 0);
		inst->AddMember(0x1746, nullptr, 0);
		inst->AddMember(0x1747, (char*)"0", 0);
		inst->AddMember(0x92a, nullptr, 0);
		inst->AddMember(0x92b, nullptr, 0);
		inst->AddMember(0x1748, (char*)"false", 0);
		inst->AddMember(0x1749, (char*)"false", 0);
		inst->AddMember(0x174a, (char*)"0.000000", 0);
		inst->AddMember(0x7c1, (char*)"false", 0);
		inst->AddMember(0x174b, (char*)"false", 0);
		inst->AddMember(0x98f, nullptr, 0);
		inst->AddMember(0x174c, nullptr, 0);
		inst->AddMember(0xdf3, (char*)"false", 0);
		//	TODO: unported 21 method handler(s) and 14 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

camera_basic_ai::Create();