class database_road_folder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_road_folder", "Node", false, false);
		
		inst->AddMember(0x98a, (char*)"2", 0);
		inst->AddMember(0x98d, (char*)"15.000000", 0);
		inst->AddMember(0x98b, (char*)"0", 0);
		inst->AddMember(0xaa3, (char*)"true", 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_road_folder::Create();