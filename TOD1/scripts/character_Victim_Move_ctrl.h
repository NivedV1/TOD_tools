class character_Victim_Move_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_Victim_Move_ctrl", "Node", false, false);
		
		inst->AddMember(0x151e, (char*)"3", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0x1521, nullptr, 0);
		//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Victim_Move_ctrl::Create();