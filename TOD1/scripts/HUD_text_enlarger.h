class HUD_text_enlarger : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_text_enlarger", "Node", false, false);
		
		//	TODO: unported 3 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_text_enlarger::Create();