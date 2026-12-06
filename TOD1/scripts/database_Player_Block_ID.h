class database_Player_Block_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_Player_Block_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x1414, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_Player_Block_ID::Create();