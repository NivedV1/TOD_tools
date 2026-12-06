class Lever_Root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Lever_Root", "Node", false, false);
		
		inst->AddMember(0x11b1, (char*)"1", 0);
		inst->AddMember(0x11b2, (char*)"0", 0);
		inst->AddMember(0x11b3, (char*)"50", 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Lever_Root::Create();