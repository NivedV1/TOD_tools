class AI_track_point : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("AI_track_point", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"11", 0);
		inst->AddMember(0x36e, (char*)"0", 0);
		inst->AddMember(0x653, (char*)"10.000000", 0);
		inst->AddMember(0x652, nullptr, 0);
		inst->AddMember(0x6cd, nullptr, 0);
		inst->AddMember(0x6cf, nullptr, 0);
		inst->AddMember(0x6ca, nullptr, 0);
		inst->AddMember(0x7c3, nullptr, 0);
		inst->AddMember(0x7c4, nullptr, 0);
		//	TODO: unported 2 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

AI_track_point::Create();