class Introcutscene_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Introcutscene_ctrl", "Node", false, false);
		
		inst->AddMember(0xe2f, (char*)"false", 0);
		inst->AddMember(0xe30, nullptr, 0);
		inst->AddMember(0xe31, nullptr, 0);
		inst->AddMember(0xe32, nullptr, 0);
		inst->AddMember(0xe33, (char*)"false", 0);
		inst->AddMember(0xe34, nullptr, 0);
		inst->AddMember(0xe35, nullptr, 0);
		inst->AddMember(0xe36, nullptr, 0);
		inst->AddMember(0xe37, (char*)"false", 0);
		//  REA evidence @0x723040 (observed): Scriptbaked("Introcutscene_ctrl", "Node", 0, 1),
		//  *(inst+0x60) = FUN_00722900 (field_60), members above verified in order (defaults
		//  "false" on 0xE2F/0xE33/0xE37). Methods (observed; AddMethod @48A690 =
		//  (id, thread, state)): 0xE4:722970->722E30, 0xE5:722970->722E40,
		//  0x282:722900->722FF0, 0x3D9:722970->722F20, 0x454:722970->722E90,
		//  0x455:722970->722EE0. Locals (observed; AddLocal @48A700):
		//  722900:null, 722970:tTRUTH (DAT_A3CEC4, DataType.h:122). Handlers unported:
		//  same protected-ScriptThread-field blocker as IntroMain.h @0x723BB0.
		//	TODO: unported 6 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Introcutscene_ctrl::Create();