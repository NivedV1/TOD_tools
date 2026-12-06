class IntroMain : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("IntroMain", "Node", false, false);
		
		inst->AddMember(0xe0a, nullptr, 0);
		inst->AddMember(0xe0b, nullptr, 0);
		inst->AddMember(0xe0c, nullptr, 0);
		inst->AddMember(0xe0d, nullptr, 0);
		inst->AddMember(0xe0e, nullptr, 0);
		inst->AddMember(0xe0f, nullptr, 0);
		inst->AddMember(0xbfb, nullptr, 0);
		inst->AddMember(0xe10, nullptr, 0);
		inst->AddMember(0xe11, nullptr, 0);
		inst->AddMember(0xe12, nullptr, 0);
		inst->AddMember(0xe13, nullptr, 0);
		inst->AddMember(0xe14, nullptr, 0);
		inst->AddMember(0xe15, nullptr, 0);
		inst->AddMember(0xe16, nullptr, 0);
		inst->AddMember(0xe17, nullptr, 0);
		inst->AddMember(0xe18, nullptr, 0);
		inst->AddMember(0xe19, nullptr, 0);
		inst->AddMember(0xe1a, nullptr, 0);
		inst->AddMember(0xe1b, nullptr, 0);
		inst->AddMember(0xe1c, nullptr, 0);
		inst->AddMember(0xe1d, nullptr, 0);
		inst->AddMember(0xe1e, nullptr, 0);
		inst->AddMember(0xdd5, nullptr, 0);
		inst->AddMember(0xe1f, nullptr, 0);
		inst->AddMember(0xe20, nullptr, 0);
		inst->AddMember(0xe21, nullptr, 0);
		inst->AddMember(0xe22, nullptr, 0);
		inst->AddMember(0xe23, nullptr, 0);
		inst->AddMember(0xbf2, (char*)"720", 0);
		inst->AddMember(0xe24, nullptr, 0);
		inst->AddMember(0xe25, nullptr, 0);
		inst->AddMember(0xe26, nullptr, 0);
		inst->AddMember(0xe27, nullptr, 0);
		inst->AddMember(0xe28, nullptr, 0);
		inst->AddMember(0xe29, nullptr, 0);
		inst->AddMember(0xe2a, nullptr, 0);
		inst->AddMember(0xe2b, nullptr, 0);
		inst->AddMember(0xe2c, nullptr, 0);
		inst->AddMember(0xe2d, nullptr, 0);
		inst->AddMember(0x6c2, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		//	TODO: unported 15 method handler(s) and 21 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

IntroMain::Create();