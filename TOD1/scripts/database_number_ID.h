class database_number_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_number_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_number_ID::Create();