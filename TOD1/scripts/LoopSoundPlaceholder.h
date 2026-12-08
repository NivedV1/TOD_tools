class LoopSoundPlaceholder : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("LoopSoundPlaceholder", "NodeSpatial", false, false);
		
		inst->AddMember(0xaa5, (char*)"false", 0);
		inst->AddMember(0xaa6, nullptr, 0);
		inst->AddMember(0xaa7, nullptr, 0);
		inst->AddMember(0xaa8, nullptr, 0);
		inst->AddMember(0xaa4, (char*)"0", 0);
		inst->AddMember(0xaa9, (char*)"false", 0);
		//	TODO: unported 13 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

LoopSoundPlaceholder::Create();