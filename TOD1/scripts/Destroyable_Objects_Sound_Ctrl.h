class Destroyable_Objects_Sound_Ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Destroyable_Objects_Sound_Ctrl", "Node", false, false);
		
		inst->AddMember(0x12f1, nullptr, 0);
		inst->AddMember(0x12f2, (char*)"0", 0);
		inst->AddMember(0x12f3, nullptr, 0);
		inst->AddMember(0x12f4, nullptr, 0);
		inst->AddMember(0x12f5, nullptr, 0);
		inst->AddMember(0x12f6, nullptr, 0);
		inst->AddMember(0x12f7, nullptr, 0);
		inst->AddMember(0x12f8, (char*)"0", 0);
		inst->AddMember(0x12f9, (char*)"0", 0);
		//	TODO: unported 8 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Destroyable_Objects_Sound_Ctrl::Create();