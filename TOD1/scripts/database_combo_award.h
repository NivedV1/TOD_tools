class database_combo_award : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_combo_award", "Node", false, false);
		
		inst->AddMember(0x10bb, nullptr, 0);
		inst->AddMember(0x10bc, nullptr, 0);
		inst->AddMember(0x10bd, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_combo_award::Create();