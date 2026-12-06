class database_subtarget : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_subtarget", "Node", false, false);
		
		inst->AddMember(0xa3f, (char*)"0", 0);
		inst->AddMember(0x16f, (char*)"1.000000", 0);
		inst->AddMember(0xa26, (char*)"false", 0);
		inst->AddMember(0xa40, nullptr, 0);
		inst->AddMember(0xa25, nullptr, 0);
		inst->AddMember(0xa2d, (char*)"false", 0);
		//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_subtarget::Create();