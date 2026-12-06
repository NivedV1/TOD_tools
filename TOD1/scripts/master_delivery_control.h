class master_delivery_control : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("master_delivery_control", "Node", false, false);
		
		inst->AddMember(0xbb9, (char*)"0", 0);
		inst->AddMember(0xbba, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

master_delivery_control::Create();