class IntroCommon : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("IntroCommon", "Node", false, false);
		
		inst->AddMember(0x3a8, nullptr, 0);
		inst->AddMember(0x3a9, nullptr, 0);
		inst->AddMember(0x3aa, nullptr, 0);
		inst->AddMember(0x3ab, nullptr, 0);
		inst->AddMember(0x3ac, nullptr, 0);
		inst->AddMember(0x3ad, nullptr, 0);
		inst->AddMember(0x3ae, nullptr, 0);
		inst->AddMember(0x5c1, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

IntroCommon::Create();