class AI_track : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("AI_track", "Node", false, false);
		
		inst->AddMember(0x68d, nullptr, 0);
		inst->AddMember(0x7c5, nullptr, 0);
		inst->AddMember(0x6cb, nullptr, 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

AI_track::Create();