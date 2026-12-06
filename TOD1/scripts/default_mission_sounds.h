class default_mission_sounds : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("default_mission_sounds", "Node", false, false);
		
		inst->AddMember(0x134e, (char*)"false", 0);
		inst->AddMember(0x134f, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_mission_sounds::Create();