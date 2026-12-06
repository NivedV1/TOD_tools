class Door_AICtrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Door_AICtrl", "Node", false, false);
		
		inst->AddMember(0x995, (char*)"1", 0);
		inst->AddMember(0x67c, nullptr, 0);
		inst->AddMember(0x9b0, nullptr, 0);
		inst->AddMember(0xf5, nullptr, 0);
		inst->AddMember(0x9c7, nullptr, 0);
		inst->AddMember(0x9c8, nullptr, 0);
		inst->AddMember(0x9aa, nullptr, 0);
		inst->AddMember(0x90f, (char*)"true", 0);
		inst->AddMember(0x9b9, (char*)"0.000000", 0);
		inst->AddMember(0x9c9, nullptr, 0);
		//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Door_AICtrl::Create();