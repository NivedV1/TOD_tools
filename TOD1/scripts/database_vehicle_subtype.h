class database_vehicle_subtype : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_vehicle_subtype", "Node", false, false);
		
		inst->AddMember(0x1375, nullptr, 0);
		inst->AddMember(0x1376, nullptr, 0);
		inst->AddMember(0x1377, nullptr, 0);
		inst->AddMember(0x1378, nullptr, 0);
		inst->AddMember(0x1379, nullptr, 0);
		inst->AddMember(0x137a, nullptr, 0);
		inst->AddMember(0x137b, nullptr, 0);
		inst->AddMember(0x137c, nullptr, 0);
		inst->AddMember(0x137d, nullptr, 0);
		inst->AddMember(0x137e, nullptr, 0);
		inst->AddMember(0x137f, nullptr, 0);
		inst->AddMember(0x1380, nullptr, 0);
		inst->AddMember(0x1381, (char*)"5.000000", 0);
		inst->AddMember(0x1382, (char*)"1.000000", 0);
		inst->AddMember(0x1383, (char*)"1.000000", 0);
		inst->AddMember(0x1384, (char*)"1.000000", 0);
		inst->AddMember(0x1371, (char*)"0", 0);
		inst->AddMember(0x1372, (char*)"0", 0);
		inst->AddMember(0x128, nullptr, 0);
		inst->AddMember(0x129, nullptr, 0);
		inst->AddMember(0x12a, nullptr, 0);
		inst->AddMember(0x65c, nullptr, 0);
		inst->AddMember(0x191, nullptr, 0);
		inst->AddMember(0x72e, nullptr, 0);
		inst->AddMember(0x72f, nullptr, 0);
		inst->AddMember(0x730, nullptr, 0);
		inst->AddMember(0x731, nullptr, 0);
		inst->AddMember(0x732, nullptr, 0);
		inst->AddMember(0x733, nullptr, 0);
		inst->AddMember(0x1242, nullptr, 0);
		inst->AddMember(0x1355, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_vehicle_subtype::Create();