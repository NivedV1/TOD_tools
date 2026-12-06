class master_ctrl_on_movable_object_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_ctrl_on_movable_object_ctrl", "Node", false, false);
		
		inst->AddMember(0xbc1, nullptr, 0);
		//	TODO: unported 5 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_ctrl_on_movable_object_ctrl::Create();