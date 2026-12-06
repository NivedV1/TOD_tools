class default_weapon : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("default_weapon", "Node", false, false);
		
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0xa78, nullptr, 0);
		inst->AddMember(0x1f0, nullptr, 0);
		inst->AddMember(0x10f2, nullptr, 0);
		inst->AddMember(0x1232, nullptr, 0);
		inst->AddMember(0x1233, nullptr, 0);
		inst->AddMember(0x11c0, (char*)"false", 0);
		inst->AddMember(0x1159, (char*)"false", 0);
		inst->AddMember(0x11c7, nullptr, 0);
		inst->AddMember(0x1234, nullptr, 0);
		inst->AddMember(0x6bb, nullptr, 0);
		inst->AddMember(0x6c0, nullptr, 0);
		inst->AddMember(0xa67, nullptr, 0);
		inst->AddMember(0xaf2, nullptr, 0);
		inst->AddMember(0x1235, nullptr, 0);
		inst->AddMember(0xd5a, nullptr, 0);
		inst->AddMember(0x10fa, nullptr, 0);
		inst->AddMember(0xd5b, nullptr, 0);
		inst->AddMember(0xa77, nullptr, 0);
		inst->AddMember(0xa76, nullptr, 0);
		inst->AddMember(0x1236, nullptr, 0);
		inst->AddMember(0x1d9, nullptr, 0);
		inst->AddMember(0x1237, nullptr, 0);
		inst->AddMember(0x1238, nullptr, 0);
		inst->AddMember(0x1239, nullptr, 0);
		inst->AddMember(0x123a, nullptr, 0);
		inst->AddMember(0xf5d, nullptr, 0);
		inst->AddMember(0xc7c, nullptr, 0);
		inst->AddMember(0xa2c, nullptr, 0);
		inst->AddMember(0x1152, nullptr, 0);
		inst->AddMember(0x111f, nullptr, 0);
		inst->AddMember(0x1153, nullptr, 0);
		inst->AddMember(0x123b, nullptr, 0);
		inst->AddMember(0x123c, nullptr, 0);
		inst->AddMember(0x123d, nullptr, 0);
		inst->AddMember(0x123e, nullptr, 0);
		inst->AddMember(0x1156, nullptr, 0);
		inst->AddMember(0x115a, nullptr, 0);
		inst->AddMember(0x123f, nullptr, 0);
		inst->AddMember(0x11bc, nullptr, 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0xa5d, nullptr, 0);
		inst->AddMember(0x10e, nullptr, 0);
		inst->AddMember(0xa5e, nullptr, 0);
		inst->AddMember(0xa5f, nullptr, 0);
		inst->AddMember(0x9d5, nullptr, 0);
		inst->AddMember(0x1240, nullptr, 0);
		inst->AddMember(0x1241, nullptr, 0);
		inst->AddMember(0x1242, nullptr, 0);
		inst->AddMember(0x1243, nullptr, 0);
		inst->AddMember(0x1244, nullptr, 0);
		inst->AddMember(0x1245, nullptr, 0);
		inst->AddMember(0x1246, nullptr, 0);
		inst->AddMember(0x291, nullptr, 0);
		//	TODO: unported 21 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_weapon::Create();