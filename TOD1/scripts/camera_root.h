class camera_root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("camera_root", "Node", false, false);
		
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x1710, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x1711, nullptr, 0);
		inst->AddMember(0x1712, nullptr, 0);
		inst->AddMember(0x1713, (char*)"1.000000", 0);
		inst->AddMember(0x1714, (char*)"-0.300000", 0);
		inst->AddMember(0x1715, (char*)"0.800000", 0);
		inst->AddMember(0x1716, (char*)"1.000000", 0);
		inst->AddMember(0x1717, (char*)"0.500000", 0);
		inst->AddMember(0x1718, (char*)"0.960000", 0);
		//	TODO: unported 3 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

camera_root::Create();