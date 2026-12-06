class database_SubMap_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_SubMap_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x1398, (char*)"true", 0);
		inst->AddMember(0xd0d, (char*)"-170.000000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_SubMap_ID::Create();