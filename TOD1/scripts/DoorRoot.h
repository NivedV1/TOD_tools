class DoorRoot : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("DoorRoot", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"13", 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x9ae, nullptr, 0);
		inst->AddMember(0x9aa, nullptr, 0);
		inst->AddMember(0x9c3, nullptr, 0);
		inst->AddMember(0x9cb, (char*)"90.000000", 0);
		inst->AddMember(0x9cc, (char*)"5.000000", 0);
		inst->AddMember(0x9c8, (char*)"1.000000", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x9c2, (char*)"true", 0);
		inst->AddMember(0x9b0, (char*)"false", 0);
		inst->AddMember(0x9a9, (char*)"false", 0);
		inst->AddMember(0x9a8, (char*)"55", 0);
		inst->AddMember(0x9c4, nullptr, 0);
		inst->AddMember(0x9c5, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0x67c, nullptr, 0);
		inst->AddMember(0x9ca, nullptr, 0);
		//	TODO: unported 3 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

DoorRoot::Create();