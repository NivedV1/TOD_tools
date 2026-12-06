class database_ram_taunts : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_ram_taunts", "Node", false, false);
		
		inst->AddMember(0x883, (char*)"6", 0);
		inst->AddMember(0x134a, (char*)"2", 0);
		//	TODO: unported 2 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_ram_taunts::Create();