class master_control_taxi_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_control_taxi_ctrl", "Node", false, false);
		
		inst->AddMember(0xbd3, nullptr, 0);
		//	TODO: unported 8 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_control_taxi_ctrl::Create();