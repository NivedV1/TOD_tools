class database_timeCtrl_Stamp : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_timeCtrl_Stamp", "Node", false, false);
		
		inst->AddMember(0x138f, nullptr, 0);
		inst->AddMember(0x1390, nullptr, 0);
		inst->AddMember(0x5b8, nullptr, 0);
		inst->AddMember(0x5b9, (char*)"false", 0);
		inst->AddMember(0x5bf, nullptr, 0);
		inst->AddMember(0x7fd, (char*)"0", 0);
		//	TODO: unported 3 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_timeCtrl_Stamp::Create();