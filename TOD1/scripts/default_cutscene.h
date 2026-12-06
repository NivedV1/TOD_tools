class default_cutscene : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("default_cutscene", "Node", false, false);
		
		inst->AddMember(0x14c5, nullptr, 0);
		//	TODO: unported 21 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_cutscene::Create();