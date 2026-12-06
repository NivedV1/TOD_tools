class database_map_specific : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_map_specific", "Node", false, false);
		
		inst->AddMember(0x1462, nullptr, 0);
		//	TODO: unported 2 method handler(s) and 8 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_map_specific::Create();