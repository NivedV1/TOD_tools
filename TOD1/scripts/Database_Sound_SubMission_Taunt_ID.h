class Database_Sound_SubMission_Taunt_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Database_Sound_SubMission_Taunt_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x883, (char*)"6", 0);
		inst->AddMember(0x134a, (char*)"1", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Database_Sound_SubMission_Taunt_ID::Create();