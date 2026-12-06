class Controller_input : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Controller_input", "Node", false, false);
		
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Controller_input::Create();