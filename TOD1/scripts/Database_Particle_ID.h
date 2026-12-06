class Database_Particle_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Database_Particle_ID", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"20", 0);
		inst->AddMember(0xa9f, (char*)"89", 0);
		inst->AddMember(0xcda, (char*)"0.000000", 0);
		inst->AddMember(0x8c4, (char*)"0.000000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Database_Particle_ID::Create();