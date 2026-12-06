class database_decal : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_decal", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x1486, (char*)"0.500000", 0);
		inst->AddMember(0x1487, (char*)"true", 0);
		inst->AddMember(0x1488, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 11 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_decal::Create();