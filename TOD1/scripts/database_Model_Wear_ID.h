class database_Model_Wear_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_Model_Wear_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x1440, nullptr, 0);
		inst->AddMember(0x1441, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_Model_Wear_ID::Create();