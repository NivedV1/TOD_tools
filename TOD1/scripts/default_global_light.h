class default_global_light : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("default_global_light", "Node", false, false);
		
		inst->AddMember(0x1350, nullptr, 0);
		inst->AddMember(0x1351, nullptr, 0);
		inst->AddMember(0x122c, nullptr, 0);
		inst->AddMember(0x924, nullptr, 0);
		inst->AddMember(0x925, nullptr, 0);
		//	TODO: unported 3 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_global_light::Create();