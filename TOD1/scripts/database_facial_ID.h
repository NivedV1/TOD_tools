class database_facial_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_facial_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"1", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_facial_ID::Create();