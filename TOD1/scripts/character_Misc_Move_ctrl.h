class character_Misc_Move_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_Misc_Move_ctrl", "Node", false, false);
		
		inst->AddMember(0x151e, (char*)"6", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		//	TODO: unported 6 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_Misc_Move_ctrl::Create();