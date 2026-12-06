class database_loadscreen : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_loadscreen", "Node", false, false);
		
		inst->AddMember(0xd06, (char*)"-1", 0);
		inst->AddMember(0xd07, (char*)"-1", 0);
		inst->AddMember(0xd08, (char*)"-1", 0);
		inst->AddMember(0xd09, (char*)"-1", 0);
		inst->AddMember(0xd0a, (char*)"-1", 0);
		inst->AddMember(0x883, (char*)"3", 0);
		inst->AddMember(0x1348, (char*)"0", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_loadscreen::Create();