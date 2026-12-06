class Destroyable_Object_Move_Ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Destroyable_Object_Move_Ctrl", "Node", false, false);
		
		inst->AddMember(0x12e0, nullptr, 0);
		inst->AddMember(0x12e1, nullptr, 0);
		inst->AddMember(0x12e2, nullptr, 0);
		inst->AddMember(0x5f7, nullptr, 0);
		inst->AddMember(0x12e3, (char*)"false", 0);
		inst->AddMember(0x12e4, nullptr, 0);
		inst->AddMember(0x71a, nullptr, 0);
		inst->AddMember(0x12e5, nullptr, 0);
		inst->AddMember(0xa64, nullptr, 0);
		inst->AddMember(0x12e6, nullptr, 0);
		inst->AddMember(0x12e7, nullptr, 0);
		inst->AddMember(0x12e8, (char*)"0.000000", 0);
		inst->AddMember(0x12e9, (char*)"false", 0);
		inst->AddMember(0x12ea, (char*)"false", 0);
		inst->AddMember(0x6fa, (char*)"5", 0);
		inst->AddMember(0x246, (char*)"0.100000", 0);
		inst->AddMember(0x738, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x71b, nullptr, 0);
		inst->AddMember(0x73e, nullptr, 0);
		//	TODO: unported 7 method handler(s) and 35 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Destroyable_Object_Move_Ctrl::Create();