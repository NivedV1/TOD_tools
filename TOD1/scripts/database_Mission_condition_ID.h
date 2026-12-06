class database_Mission_condition_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_Mission_condition_ID", "Node", false, false);
		
		inst->AddMember(0xb43, (char*)"-1", 0);
		inst->AddMember(0xb42, (char*)"2", 0);
		inst->AddMember(0x1466, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_Mission_condition_ID::Create();