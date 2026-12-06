class database_damage_modifier : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_damage_modifier", "Node", false, false);
		
		inst->AddMember(0xaf5, (char*)"1.000000", 0);
		inst->AddMember(0x1489, (char*)"1.000000", 0);
		inst->AddMember(0x649, (char*)"1.000000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_damage_modifier::Create();