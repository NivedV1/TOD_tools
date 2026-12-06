class master_control_user_properties : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_user_properties", "Node", false, false);
		
		inst->AddMember(0xbc2, (char*)"true", 0);
		inst->AddMember(0xbc3, (char*)"0.400000", 0);
		inst->AddMember(0xbc4, (char*)"0.200000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_user_properties::Create();