class Fake_Elevator_Root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Fake_Elevator_Root", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"21", 0);
		inst->AddMember(0x9c4, nullptr, 0);
		inst->AddMember(0x9c5, nullptr, 0);
		inst->AddMember(0x75c, (char*)"false", 0);
		inst->AddMember(0x9c6, nullptr, 0);
		//	TODO: unported 2 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Fake_Elevator_Root::Create();