class database_unique_combo_move : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_unique_combo_move", "Node", false, false);
		
		inst->AddMember(0x134c, (char*)"0", 0);
		inst->AddMember(0x134d, nullptr, 0);
		inst->AddMember(0x1385, (char*)"-1", 0);
		inst->AddMember(0x1386, nullptr, 0);
		inst->AddMember(0x134b, (char*)"-1", 0);
		inst->AddMember(0x1387, (char*)"1.000000", 0);
		inst->AddMember(0x1388, nullptr, 0);
		inst->AddMember(0x883, (char*)"5", 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_unique_combo_move::Create();