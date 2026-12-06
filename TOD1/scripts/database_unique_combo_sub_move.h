class database_unique_combo_sub_move : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_unique_combo_sub_move", "Node", false, false);
		
		inst->AddMember(0x7ec, (char*)"1", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_unique_combo_sub_move::Create();