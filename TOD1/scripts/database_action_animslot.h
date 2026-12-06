class database_action_animslot : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_action_animslot", "Node", false, false);
		
		inst->AddMember(0x14c4, (char*)"true", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_action_animslot::Create();