class character_special_Move_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("character_special_Move_ctrl", "Node", false, false);
		
		inst->AddMember(0x151e, (char*)"5", 0);
		inst->AddMember(0x151f, (char*)"-1", 0);
		inst->AddMember(0x1520, (char*)"false", 0);
		inst->AddMember(0x1532, nullptr, 0);
		inst->AddMember(0x1557, nullptr, 0);
		inst->AddMember(0xd68, nullptr, 0);
		inst->AddMember(0xa1d, nullptr, 0);
		inst->AddMember(0x1558, (char*)"0", 0);
		inst->AddMember(0x1559, (char*)"false", 0);
		inst->AddMember(0x155a, (char*)"false", 0);
		inst->AddMember(0x155b, (char*)"false", 0);
		inst->AddMember(0x155c, nullptr, 0);
		inst->AddMember(0x155d, nullptr, 0);
		inst->AddMember(0x155e, nullptr, 0);
		inst->AddMember(0x155f, nullptr, 0);
		inst->AddMember(0x1560, nullptr, 0);
		inst->AddMember(0x1561, (char*)"false", 0);
		inst->AddMember(0x1562, nullptr, 0);
		inst->AddMember(0x1106, nullptr, 0);
		inst->AddMember(0x1563, (char*)"false", 0);
		inst->AddMember(0x140f, nullptr, 0);
		//	TODO: unported 32 method handler(s) and 61 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

character_special_Move_ctrl::Create();