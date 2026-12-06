class tutorial_root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("tutorial_root", "Node", false, false);
		
		inst->AddMember(0x7c6, const_cast<char*>("0"), 0); // TutorialEntryNum:integer
		inst->AddMember(0x7c7, nullptr, 0); // CaptionIndex:integer
		inst->AddMember(0x7c8, nullptr, 0); // DescriptionIndex:integer
		inst->AddMember(0x7c9, const_cast<char*>("false"), 0); // Completed:truth
		
		inst->CalculateSize();
		
		return inst;
	};
};

tutorial_root::Create();