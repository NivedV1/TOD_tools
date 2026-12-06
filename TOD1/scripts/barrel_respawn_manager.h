class barrel_respawn_manager : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("barrel_respawn_manager", "Node", false, false);
		
		inst->AddMember(0x132d, nullptr, 0);
		inst->AddMember(0x132e, nullptr, 0);
		inst->AddMember(0x132f, nullptr, 0);
		inst->AddMember(0x1330, (char*)"0", 0);
		//	TODO: unported 1 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

barrel_respawn_manager::Create();