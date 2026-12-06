class IntroInputCtrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("IntroInputCtrl", "Node", false, false);
		
		inst->AddMember(0x945, nullptr, 0);
		inst->AddMember(0xc55, nullptr, 0);
		inst->AddMember(0xc56, nullptr, 0);
		inst->AddMember(0xc57, nullptr, 0);
		inst->AddMember(0xc9e, nullptr, 0);
		inst->AddMember(0xe2e, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

IntroInputCtrl::Create();