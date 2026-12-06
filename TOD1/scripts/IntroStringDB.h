class IntroStringDB : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("IntroStringDB", "Node", false, false);
		
		inst->AddMember(0xdf4, nullptr, 0);
		inst->AddMember(0xdf5, nullptr, 0);
		inst->AddMember(0xdf6, nullptr, 0);
		inst->AddMember(0xdf7, nullptr, 0);
		inst->AddMember(0xdf8, nullptr, 0);
		inst->AddMember(0xdf9, nullptr, 0);
		inst->AddMember(0xdfa, nullptr, 0);
		inst->AddMember(0xdfb, nullptr, 0);
		inst->AddMember(0xdfc, nullptr, 0);
		inst->AddMember(0xdfd, nullptr, 0);
		inst->AddMember(0xdfe, nullptr, 0);
		inst->AddMember(0xdff, nullptr, 0);
		inst->AddMember(0xe00, nullptr, 0);
		inst->AddMember(0xe01, nullptr, 0);
		inst->AddMember(0xe02, nullptr, 0);
		inst->AddMember(0xe03, nullptr, 0);
		inst->AddMember(0xe04, nullptr, 0);
		inst->AddMember(0xe05, nullptr, 0);
		inst->AddMember(0xe06, nullptr, 0);
		inst->AddMember(0xe07, nullptr, 0);
		inst->AddMember(0xe08, nullptr, 0);
		inst->AddMember(0xe09, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

IntroStringDB::Create();