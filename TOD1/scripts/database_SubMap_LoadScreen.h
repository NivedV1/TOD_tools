class database_SubMap_LoadScreen : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_SubMap_LoadScreen", "Node", false, false);
		
		inst->AddMember(0xd0b, nullptr, 0);
		inst->AddMember(0x883, (char*)"3", 0);
		inst->AddMember(0x1348, (char*)"2", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_SubMap_LoadScreen::Create();