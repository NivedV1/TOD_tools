class database_input_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_input_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0xe9d, (char*)"true", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_input_ID::Create();