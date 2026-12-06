class Bullet_Manager : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Bullet_Manager", "Node", false, false);
		
		inst->AddMember(0x373, nullptr, 0);
		inst->AddMember(0x36e, nullptr, 0);
		inst->AddMember(0x1288, nullptr, 0);
		inst->AddMember(0x1289, nullptr, 0);
		inst->AddMember(0x128a, nullptr, 0);
		inst->AddMember(0x128b, nullptr, 0);
		inst->AddMember(0x128c, nullptr, 0);
		inst->AddMember(0x128d, nullptr, 0);
		inst->AddMember(0x128e, (char*)"0", 0);
		inst->AddMember(0x128f, nullptr, 0);
		inst->AddMember(0x1290, nullptr, 0);
		inst->AddMember(0x1291, nullptr, 0);
		inst->AddMember(0x1292, nullptr, 0);
		//	TODO: unported 5 method handler(s) and 12 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Bullet_Manager::Create();