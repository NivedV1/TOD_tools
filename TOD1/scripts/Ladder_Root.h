class Ladder_Root : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Ladder_Root", "Node", false, false);
		
		inst->AddMember(0x12bc, nullptr, 0);
		inst->AddMember(0x12bd, nullptr, 0);
		inst->AddMember(0x12be, nullptr, 0);
		inst->AddMember(0x12bf, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 9 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Ladder_Root::Create();