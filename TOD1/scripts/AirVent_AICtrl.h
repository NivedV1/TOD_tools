class AirVent_AICtrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("AirVent_AICtrl", "Node", false, false);
		
		inst->AddMember(0x9cd, (char*)"1", 0);
		inst->AddMember(0x9ce, nullptr, 0);
		inst->AddMember(0x9cf, nullptr, 0);
		inst->AddMember(0x9d0, nullptr, 0);
		inst->AddMember(0x78, nullptr, 0);
		inst->AddMember(0x9d1, nullptr, 0);
		inst->AddMember(0x9d2, nullptr, 0);
		inst->AddMember(0x9d3, nullptr, 0);
		inst->AddMember(0x10e, nullptr, 0);
		inst->AddMember(0x9d4, nullptr, 0);
		inst->AddMember(0x105, nullptr, 0);
		inst->AddMember(0x9d5, nullptr, 0);
		//	TODO: unported 6 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

AirVent_AICtrl::Create();