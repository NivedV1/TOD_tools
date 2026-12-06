class database_LoadSprite_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_LoadSprite_ID", "Node", false, false);
		
		inst->AddMember(0x147c, (char*)"-1", 0);
		inst->AddMember(0x147d, (char*)"-1", 0);
		inst->AddMember(0x147e, (char*)"-1", 0);
		inst->AddMember(0x147f, (char*)"-1", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_LoadSprite_ID::Create();