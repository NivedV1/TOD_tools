class database_combo_chain : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_combo_chain", "Node", false, false);
		
		inst->AddMember(0x1492, (char*)"0", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_combo_chain::Create();