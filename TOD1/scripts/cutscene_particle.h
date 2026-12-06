class cutscene_particle : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("cutscene_particle", "Node", false, false);
		
		inst->AddMember(0x8c0, (char*)"11", 0);
		inst->AddMember(0x8c3, nullptr, 0);
		//	TODO: unported 4 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

cutscene_particle::Create();