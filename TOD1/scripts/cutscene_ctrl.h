class cutscene_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("cutscene_ctrl", "Node", false, false);
		
		inst->AddMember(0xe2f, (char*)"false", 0);
		inst->AddMember(0xe30, nullptr, 0);
		inst->AddMember(0x93e, (char*)"true", 0);
		inst->AddMember(0x919, (char*)"true", 0);
		inst->AddMember(0x8d5, nullptr, 0);
		inst->AddMember(0x5b6, nullptr, 0);
		inst->AddMember(0xe31, nullptr, 0);
		inst->AddMember(0xe32, nullptr, 0);
		inst->AddMember(0x14c6, nullptr, 0);
		inst->AddMember(0xe33, (char*)"false", 0);
		inst->AddMember(0x115f, nullptr, 0);
		inst->AddMember(0xe34, nullptr, 0);
		inst->AddMember(0xe35, nullptr, 0);
		inst->AddMember(0xe36, nullptr, 0);
		inst->AddMember(0x14c7, (char*)"false", 0);
		inst->AddMember(0xe37, (char*)"false", 0);
		inst->AddMember(0x883, (char*)"4", 0);
		//	TODO: unported 8 method handler(s) and 7 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

cutscene_ctrl::Create();