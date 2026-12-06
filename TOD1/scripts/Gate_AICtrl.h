class Gate_AICtrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Gate_AICtrl", "Node", false, false);
		
		inst->AddMember(0x995, (char*)"1", 0);
		inst->AddMember(0x9b1, nullptr, 0);
		inst->AddMember(0x9b2, nullptr, 0);
		inst->AddMember(0x9b0, nullptr, 0);
		inst->AddMember(0x9b3, nullptr, 0);
		inst->AddMember(0x9b4, nullptr, 0);
		inst->AddMember(0x9b5, nullptr, 0);
		inst->AddMember(0x9b6, nullptr, 0);
		inst->AddMember(0x9b7, nullptr, 0);
		inst->AddMember(0x9b8, nullptr, 0);
		inst->AddMember(0x9ad, nullptr, 0);
		inst->AddMember(0x90f, (char*)"true", 0);
		inst->AddMember(0x9b9, (char*)"0.000000", 0);
		//	TODO: unported 4 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Gate_AICtrl::Create();