class database_mission_award_info : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_mission_award_info", "Node", false, false);
		
		inst->AddMember(0x11b8, nullptr, 0);
		inst->AddMember(0x1058, nullptr, 0);
		inst->AddMember(0x86f, nullptr, 0);
		inst->AddMember(0x1059, nullptr, 0);
		inst->AddMember(0x1467, (char*)"0.000000", 0);
		inst->AddMember(0x105b, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_mission_award_info::Create();