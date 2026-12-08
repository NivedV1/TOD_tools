class IntroInputCtrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("IntroInputCtrl", "Node", false, false);
		
		inst->AddMember(0x945, nullptr, 0);
		inst->AddMember(0xc55, nullptr, 0);
		inst->AddMember(0xc56, nullptr, 0);
		inst->AddMember(0xc57, nullptr, 0);
		inst->AddMember(0xc9e, nullptr, 0);
		inst->AddMember(0xe2e, nullptr, 0);
		//  REA evidence @0x723500 (observed): Scriptbaked("IntroInputCtrl", "Node", 0, 1),
		//  *(inst+0x60) = FUN_00723210 (field_60), members above verified in order.
		//  Method (observed; AddMethod @48A690): id 0x13A: thread 723210 -> state 7233E0.
		//  Locals (observed; AddLocal @48A700): 723210:null, 723280:null. Handler
		//  unported: same protected-ScriptThread-field blocker as IntroMain.h @0x723BB0.
		//	TODO: unported 1 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

IntroInputCtrl::Create();