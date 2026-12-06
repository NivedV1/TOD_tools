class database_Map_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_Map_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x147b, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_Map_ID::Create();