class Introcutscene_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Introcutscene_ctrl", "Node", false, false);
		
		inst->AddMember(0xe2f, (char*)"false", 0);
		inst->AddMember(0xe30, nullptr, 0);
		inst->AddMember(0xe31, nullptr, 0);
		inst->AddMember(0xe32, nullptr, 0);
		inst->AddMember(0xe33, (char*)"false", 0);
		inst->AddMember(0xe34, nullptr, 0);
		inst->AddMember(0xe35, nullptr, 0);
		inst->AddMember(0xe36, nullptr, 0);
		inst->AddMember(0xe37, (char*)"false", 0);
		//	TODO: unported 6 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Introcutscene_ctrl::Create();