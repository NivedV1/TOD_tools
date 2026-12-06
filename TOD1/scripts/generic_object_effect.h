class generic_object_effect : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("generic_object_effect", "Node", false, false);
		
		inst->AddMember(0x11f1, nullptr, 0);
		inst->AddMember(0x11f2, (char*)"false", 0);
		inst->AddMember(0x11f3, (char*)"false", 0);
		inst->AddMember(0x11f4, (char*)"1.000000", 0);
		inst->AddMember(0x11f5, (char*)"0.000000", 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x11f6, (char*)"true", 0);
		inst->AddMember(0x7b5, (char*)"50.000000", 0);
		inst->AddMember(0x11f7, (char*)"0.250000", 0);
		inst->AddMember(0x11f8, (char*)"1.000000", 0);
		inst->AddMember(0x11f9, (char*)"1.000000", 0);
		inst->AddMember(0x11fa, (char*)"0.000000", 0);
		inst->AddMember(0x11fb, nullptr, 0);
		inst->AddMember(0x11fc, (char*)"false", 0);
		inst->AddMember(0x11fd, (char*)"true", 0);
		inst->AddMember(0x11fe, (char*)"0.000000", 0);
		inst->AddMember(0x11ff, (char*)"0.300000", 0);
		inst->AddMember(0x1200, (char*)"0.000000", 0);
		inst->AddMember(0x1201, (char*)"0.600000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x1202, (char*)"false", 0);
		inst->AddMember(0x1203, (char*)"10.000000", 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0x1204, (char*)"false", 0);
		inst->AddMember(0x1205, (char*)"0.050000", 0);
		inst->AddMember(0x1206, (char*)"1.000000", 0);
		inst->AddMember(0xa3, nullptr, 0);
		inst->AddMember(0x1207, (char*)"false", 0);
		inst->AddMember(0x1208, (char*)"0.050000", 0);
		inst->AddMember(0x1209, (char*)"1.000000", 0);
		inst->AddMember(0x120a, (char*)"false", 0);
		inst->AddMember(0x120b, (char*)"false", 0);
		inst->AddMember(0x120c, (char*)"false", 0);
		inst->AddMember(0xab, nullptr, 0);
		inst->AddMember(0x120d, (char*)"false", 0);
		inst->AddMember(0x120e, (char*)"false", 0);
		inst->AddMember(0x120f, (char*)"0.200000", 0);
		inst->AddMember(0x1210, (char*)"0.000000", 0);
		inst->AddMember(0x1211, (char*)"0.000000", 0);
		inst->AddMember(0x1212, (char*)"0.000000", 0);
		inst->AddMember(0x1213, (char*)"0.000000", 0);
		inst->AddMember(0x1214, (char*)"0", 0);
		inst->AddMember(0x1215, nullptr, 0);
		inst->AddMember(0x1216, (char*)"false", 0);
		inst->AddMember(0x1217, nullptr, 0);
		inst->AddMember(0x1218, (char*)"false", 0);
		inst->AddMember(0x1219, (char*)"25.000000", 0);
		inst->AddMember(0x121a, (char*)"2.000000", 0);
		inst->AddMember(0x121b, (char*)"true", 0);
		inst->AddMember(0x11a3, nullptr, 0);
		inst->AddMember(0x97e, (char*)"true", 0);
		inst->AddMember(0x11a4, nullptr, 0);
		inst->AddMember(0x121c, (char*)"0.000000", 0);
		inst->AddMember(0x121d, (char*)"0.000000", 0);
		inst->AddMember(0x121e, (char*)"0.000000", 0);
		inst->AddMember(0x121f, (char*)"0", 0);
		inst->AddMember(0x1220, (char*)"0.000000", 0);
		inst->AddMember(0x1221, (char*)"0.000000", 0);
		inst->AddMember(0x1222, (char*)"0.000000", 0);
		inst->AddMember(0x1223, (char*)"0.000000", 0);
		inst->AddMember(0x1224, (char*)"0.000000", 0);
		inst->AddMember(0x1225, (char*)"0.000000", 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0x7e9, nullptr, 0);
		inst->AddMember(0x1226, nullptr, 0);
		inst->AddMember(0x1227, (char*)"0.000000", 0);
		//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

generic_object_effect::Create();