class default_lightEmitters : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("default_lightEmitters", "Node", false, false);
		
		inst->AddMember(0x1277, nullptr, 0);
		inst->AddMember(0x1278, nullptr, 0);
		inst->AddMember(0x1279, nullptr, 0);
		inst->AddMember(0x127a, nullptr, 0);
		inst->AddMember(0x5cb, nullptr, 0);
		inst->AddMember(0x127b, nullptr, 0);
		inst->AddMember(0x84d, nullptr, 0);
		inst->AddMember(0xb29, nullptr, 0);
		//	TODO: unported 8 method handler(s) and 4 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_lightEmitters::Create();