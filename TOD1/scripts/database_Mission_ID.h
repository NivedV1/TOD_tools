class database_Mission_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_Mission_ID", "Node", false, false);
		
		inst->AddMember(0xb43, (char*)"-1", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_Mission_ID::Create();