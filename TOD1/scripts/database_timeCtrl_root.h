class database_timeCtrl_root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_timeCtrl_root", "Node", false, false);
		
		inst->AddMember(0x1391, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_timeCtrl_root::Create();