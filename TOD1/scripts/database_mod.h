class database_mod : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_mod", "Node", false, false);
		
		inst->AddMember(0x11b7, nullptr, 0);
		inst->AddMember(0x145f, nullptr, 0);
		inst->AddMember(0x1460, nullptr, 0);
		inst->AddMember(0x1461, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_mod::Create();