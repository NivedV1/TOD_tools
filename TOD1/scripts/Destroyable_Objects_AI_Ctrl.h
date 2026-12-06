class Destroyable_Objects_AI_Ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Destroyable_Objects_AI_Ctrl", "Node", false, false);
		
		inst->AddMember(0x64a, nullptr, 0);
		inst->AddMember(0x64b, nullptr, 0);
		inst->AddMember(0x64c, nullptr, 0);
		inst->AddMember(0x64e, nullptr, 0);
		inst->AddMember(0x12fa, nullptr, 0);
		inst->AddMember(0x12ec, nullptr, 0);
		inst->AddMember(0x12fb, (char*)"0", 0);
		inst->AddMember(0x619, (char*)"100.000000", 0);
		inst->AddMember(0x618, (char*)"0.000000", 0);
		inst->AddMember(0x676, nullptr, 0);
		//	TODO: unported 10 method handler(s) and 18 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Destroyable_Objects_AI_Ctrl::Create();