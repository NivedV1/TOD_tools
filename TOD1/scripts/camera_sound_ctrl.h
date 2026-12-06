class camera_sound_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("camera_sound_ctrl", "Node", false, false);
		
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x16da, nullptr, 0);
		inst->AddMember(0x16db, nullptr, 0);
		inst->AddMember(0x16dc, nullptr, 0);
		inst->AddMember(0x16dd, nullptr, 0);
		inst->AddMember(0x16de, nullptr, 0);
		inst->AddMember(0x16df, nullptr, 0);
		inst->AddMember(0x16e0, nullptr, 0);
		inst->AddMember(0xbde, nullptr, 0);
		inst->AddMember(0xbdd, nullptr, 0);
		inst->AddMember(0x16e1, nullptr, 0);
		inst->AddMember(0x16e2, nullptr, 0);
		inst->AddMember(0x16e3, nullptr, 0);
		inst->AddMember(0xbdb, nullptr, 0);
		inst->AddMember(0x16e4, nullptr, 0);
		inst->AddMember(0xbdc, nullptr, 0);
		inst->AddMember(0x16e5, nullptr, 0);
		inst->AddMember(0xbec, nullptr, 0);
		inst->AddMember(0x621, nullptr, 0);
		inst->AddMember(0x16e6, nullptr, 0);
		inst->AddMember(0x16e7, nullptr, 0);
		inst->AddMember(0x16e8, (char*)"false", 0);
		inst->AddMember(0x16e9, (char*)"false", 0);
		inst->AddMember(0xc62, nullptr, 0);
		inst->AddMember(0x16ea, nullptr, 0);
		inst->AddMember(0x16eb, nullptr, 0);
		inst->AddMember(0x16ec, (char*)"10", 0);
		inst->AddMember(0x16ed, (char*)"0", 0);
		inst->AddMember(0x16ee, (char*)"0.000000", 0);
		inst->AddMember(0x965, (char*)"false", 0);
		inst->AddMember(0x16ef, (char*)"1.000000", 0);
		inst->AddMember(0x16f0, (char*)"0.000000", 0);
		inst->AddMember(0x16f1, (char*)"1.000000", 0);
		inst->AddMember(0x16f2, (char*)"0.000000", 0);
		inst->AddMember(0x16f3, (char*)"1.000000", 0);
		inst->AddMember(0x16f4, (char*)"0.000000", 0);
		inst->AddMember(0x16f5, (char*)"1.000000", 0);
		inst->AddMember(0x16f6, (char*)"0.000000", 0);
		inst->AddMember(0x16f7, (char*)"1.000000", 0);
		inst->AddMember(0x16f8, (char*)"0.000000", 0);
		inst->AddMember(0x16f9, (char*)"2", 0);
		inst->AddMember(0x16fa, (char*)"false", 0);
		inst->AddMember(0x16fb, (char*)"false", 0);
		inst->AddMember(0x16fc, (char*)"false", 0);
		inst->AddMember(0x15e4, (char*)"false", 0);
		inst->AddMember(0x16fd, (char*)"0.000000", 0);
		inst->AddMember(0x16fe, (char*)"1.000000", 0);
		inst->AddMember(0x16ff, (char*)"0", 0);
		inst->AddMember(0x1700, (char*)"0", 0);
		inst->AddMember(0xbd6, nullptr, 0);
		inst->AddMember(0x1701, nullptr, 0);
		inst->AddMember(0x1702, nullptr, 0);
		inst->AddMember(0x1703, (char*)"-1", 0);
		inst->AddMember(0x14c8, nullptr, 0);
		inst->AddMember(0x165b, nullptr, 0);
		inst->AddMember(0x1704, nullptr, 0);
		inst->AddMember(0x1705, nullptr, 0);
		inst->AddMember(0x1230, (char*)"false", 0);
		inst->AddMember(0x1231, nullptr, 0);
		inst->AddMember(0x1706, (char*)"true", 0);
		inst->AddMember(0x14f7, nullptr, 0);
		inst->AddMember(0x1707, (char*)"false", 0);
		inst->AddMember(0x1708, (char*)"false", 0);
		inst->AddMember(0x1709, (char*)"false", 0);
		inst->AddMember(0xd0c, (char*)"false", 0);
		inst->AddMember(0x170a, nullptr, 0);
		inst->AddMember(0x170b, (char*)"true", 0);
		inst->AddMember(0x170c, (char*)"false", 0);
		inst->AddMember(0x170d, (char*)"false", 0);
		inst->AddMember(0x170e, (char*)"false", 0);
		inst->AddMember(0x170f, nullptr, 0);
		//	TODO: unported 70 method handler(s) and 115 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

camera_sound_ctrl::Create();