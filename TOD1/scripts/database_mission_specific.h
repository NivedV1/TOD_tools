class database_mission_specific : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_mission_specific", "Node", false, false);
		
		inst->AddMember(0x1462, nullptr, 0);
		inst->AddMember(0x1463, nullptr, 0);
		//	TODO: unported 2 method handler(s) and 16 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_mission_specific::Create();