class database_combo_enemy_state : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_combo_enemy_state", "Node", false, false);
		
		inst->AddMember(0xa9f, nullptr, 0);
		inst->AddMember(0x1349, (char*)"0", 0);
		inst->AddMember(0x1242, (char*)"0", 0);
		inst->AddMember(0x883, (char*)"5", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_combo_enemy_state::Create();