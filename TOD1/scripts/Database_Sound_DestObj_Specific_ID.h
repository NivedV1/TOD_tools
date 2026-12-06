class Database_Sound_DestObj_Specific_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Database_Sound_DestObj_Specific_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Database_Sound_DestObj_Specific_ID::Create();