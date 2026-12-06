class database_combo_type : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_combo_type", "Node", false, false);
		
		inst->AddMember(0xa9f, (char*)"0", 0);
		inst->AddMember(0x1349, (char*)"0", 0);
		inst->AddMember(0x148b, nullptr, 0);
		inst->AddMember(0x148c, nullptr, 0);
		inst->AddMember(0x148d, nullptr, 0);
		inst->AddMember(0x148e, nullptr, 0);
		inst->AddMember(0x148f, nullptr, 0);
		inst->AddMember(0x1490, nullptr, 0);
		inst->AddMember(0x1491, nullptr, 0);
		inst->AddMember(0x883, (char*)"5", 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_combo_type::Create();