class default_loopSoundEmitters : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("default_loopSoundEmitters", "Node", false, false);
		
		inst->AddMember(0x1270, nullptr, 0);
		inst->AddMember(0x1271, nullptr, 0);
		inst->AddMember(0x1272, nullptr, 0);
		inst->AddMember(0x1273, nullptr, 0);
		inst->AddMember(0x1274, (char*)"false", 0);
		inst->AddMember(0x1275, (char*)"0", 0);
		inst->AddMember(0x1276, (char*)"false", 0);
		//	TODO: unported 4 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

default_loopSoundEmitters::Create();