class database_vehicle_type : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_vehicle_type", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x60e, (char*)"0", 0);
		inst->AddMember(0x619, (char*)"700.000000", 0);
		inst->AddMember(0x685, (char*)"250.000000", 0);
		inst->AddMember(0x683, (char*)"500.000000", 0);
		inst->AddMember(0x684, (char*)"10.000000", 0);
		inst->AddMember(0x646, (char*)"5.000000", 0);
		inst->AddMember(0x128, (char*)"15.000000", 0);
		inst->AddMember(0x129, (char*)"0.900000", 0);
		inst->AddMember(0x12a, (char*)"1.400000", 0);
		inst->AddMember(0x65c, (char*)"6.100000", 0);
		inst->AddMember(0x191, (char*)"400.000000", 0);
		inst->AddMember(0x72e, (char*)"0.900000", 0);
		inst->AddMember(0x72f, (char*)"20.000000", 0);
		inst->AddMember(0x730, (char*)"1.050000", 0);
		inst->AddMember(0x731, (char*)"5.000000", 0);
		inst->AddMember(0x732, (char*)"0.400000", 0);
		inst->AddMember(0x733, (char*)"5.000000", 0);
		inst->AddMember(0x71c, (char*)"1.000000", 0);
		inst->AddMember(0x700, (char*)"5.000000", 0);
		inst->AddMember(0x701, (char*)"1.000000", 0);
		inst->AddMember(0x6b4, (char*)"1.000000", 0);
		inst->AddMember(0x6b2, (char*)"1.000000", 0);
		inst->AddMember(0x705, (char*)"1.000000", 0);
		inst->AddMember(0x706, (char*)"1.000000", 0);
		inst->AddMember(0x714, (char*)"1000.000000", 0);
		inst->AddMember(0x7b1, (char*)"12000.000000", 0);
		inst->AddMember(0x1242, (char*)"0", 0);
		inst->AddMember(0x1355, (char*)"0", 0);
		inst->AddMember(0x1349, (char*)"0", 0);
		inst->AddMember(0x7bf, (char*)"2.000000", 0);
		inst->AddMember(0x7bd, (char*)"2.000000", 0);
		inst->AddMember(0x7be, (char*)"2.000000", 0);
		inst->AddMember(0x7b2, (char*)"0.400000", 0);
		inst->AddMember(0x7b3, (char*)"0.150000", 0);
		inst->AddMember(0x7b4, (char*)"4.000000", 0);
		inst->AddMember(0x7b5, (char*)"0.800000", 0);
		inst->AddMember(0x7b6, (char*)"1.000000", 0);
		inst->AddMember(0x7b7, (char*)"2.000000", 0);
		inst->AddMember(0x7b8, (char*)"0.500000", 0);
		inst->AddMember(0x7ba, (char*)"5.000000", 0);
		inst->AddMember(0x7b9, (char*)"2.300000", 0);
		inst->AddMember(0x7bb, (char*)"0.800000", 0);
		inst->AddMember(0x7b0, nullptr, 0);
		inst->AddMember(0x883, (char*)"5", 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_vehicle_type::Create();