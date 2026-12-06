class database_goodie_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_goodie_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"-1", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_goodie_ID::Create();