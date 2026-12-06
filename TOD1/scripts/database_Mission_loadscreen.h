class database_Mission_loadscreen : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_Mission_loadscreen", "Node", false, false);
		
		inst->AddMember(0xb43, (char*)"-1", 0);
		inst->AddMember(0x883, (char*)"3", 0);
		inst->AddMember(0x1348, (char*)"1", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_Mission_loadscreen::Create();