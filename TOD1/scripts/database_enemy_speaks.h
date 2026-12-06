class database_enemy_speaks : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_enemy_speaks", "Node", false, false);
		
		inst->AddMember(0x1485, (char*)"0", 0);
		inst->AddMember(0x883, (char*)"6", 0);
		inst->AddMember(0x134a, (char*)"3", 0);
		//	TODO: unported 2 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_enemy_speaks::Create();