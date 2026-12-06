class database_combo_string_ID : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_combo_string_ID", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x1349, (char*)"0", 0);
		inst->AddMember(0x883, (char*)"5", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_combo_string_ID::Create();