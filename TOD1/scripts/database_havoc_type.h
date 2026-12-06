class database_havoc_type : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_havoc_type", "Node", false, false);
		
		inst->AddMember(0x1484, (char*)"1.100000", 0);
		inst->AddMember(0x12e4, (char*)"0.700000", 0);
		inst->AddMember(0x131c, (char*)"1.000000", 0);
		inst->AddMember(0x12e5, (char*)"1.000000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_havoc_type::Create();