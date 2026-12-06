class init_IntroCommon : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("init_IntroCommon", "Node", false, false);
		
		//	TODO: unported 1 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

init_IntroCommon::Create();