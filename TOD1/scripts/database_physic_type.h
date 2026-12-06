class database_physic_type : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_physic_type", "Node", false, false);
		
		inst->AddMember(0x191, (char*)"100.000000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_physic_type::Create();