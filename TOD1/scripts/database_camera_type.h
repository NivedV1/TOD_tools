class database_camera_type : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_camera_type", "Node", false, false);
		
		inst->AddMember(0x7b3, (char*)"0.080000", 0);
		inst->AddMember(0x7b4, (char*)"8.500000", 0);
		inst->AddMember(0x7b5, (char*)"0.200000", 0);
		inst->AddMember(0x7b6, (char*)"0.300000", 0);
		inst->AddMember(0x7b7, (char*)"0.000000", 0);
		inst->AddMember(0x7b8, (char*)"0.500000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_camera_type::Create();