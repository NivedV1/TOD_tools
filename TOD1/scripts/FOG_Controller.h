class FOG_Controller : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("FOG_Controller", "Node", false, false);
		
		inst->AddMember(0x1228, nullptr, 0);
		inst->AddMember(0x1229, nullptr, 0);
		inst->AddMember(0x122a, nullptr, 0);
		inst->AddMember(0x122b, nullptr, 0);
		inst->AddMember(0x122c, nullptr, 0);
		inst->AddMember(0x122d, nullptr, 0);
		inst->AddMember(0x122e, nullptr, 0);
		inst->AddMember(0x122f, nullptr, 0);
		inst->AddMember(0x8e3, nullptr, 0);
		inst->AddMember(0x8e4, nullptr, 0);
		inst->AddMember(0x8e5, nullptr, 0);
		inst->AddMember(0x8e6, nullptr, 0);
		inst->AddMember(0xd05, nullptr, 0);
		inst->AddMember(0x1230, (char*)"false", 0);
		inst->AddMember(0x1231, nullptr, 0);
		//	TODO: unported 4 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

FOG_Controller::Create();