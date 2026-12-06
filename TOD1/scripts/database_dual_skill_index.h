class database_dual_skill_index : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_dual_skill_index", "Node", false, false);
		
		inst->AddMember(0x1410, nullptr, 0);
		inst->AddMember(0x13b6, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_dual_skill_index::Create();