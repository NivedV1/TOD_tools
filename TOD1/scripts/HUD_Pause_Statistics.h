class HUD_Pause_Statistics : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_Pause_Statistics", "Node", false, false);
		
		inst->AddMember(0xf20, nullptr, 0);
		inst->AddMember(0xf21, nullptr, 0);
		inst->AddMember(0xf22, nullptr, 0);
		inst->AddMember(0xf23, nullptr, 0);
		inst->AddMember(0xf24, nullptr, 0);
		inst->AddMember(0xf25, nullptr, 0);
		inst->AddMember(0xf26, nullptr, 0);
		inst->AddMember(0xf27, nullptr, 0);
		inst->AddMember(0xf28, nullptr, 0);
		inst->AddMember(0xf29, nullptr, 0);
		inst->AddMember(0xf2a, nullptr, 0);
		inst->AddMember(0xf2b, nullptr, 0);
		inst->AddMember(0xf2c, nullptr, 0);
		inst->AddMember(0xf2d, nullptr, 0);
		inst->AddMember(0xf2e, nullptr, 0);
		inst->AddMember(0xf2f, nullptr, 0);
		inst->AddMember(0xf30, nullptr, 0);
		inst->AddMember(0xf31, nullptr, 0);
		inst->AddMember(0xf32, nullptr, 0);
		inst->AddMember(0xf33, nullptr, 0);
		inst->AddMember(0xf34, nullptr, 0);
		inst->AddMember(0xf35, nullptr, 0);
		inst->AddMember(0xf36, nullptr, 0);
		inst->AddMember(0xf37, nullptr, 0);
		inst->AddMember(0xf38, nullptr, 0);
		inst->AddMember(0xf39, nullptr, 0);
		inst->AddMember(0xf3a, nullptr, 0);
		inst->AddMember(0xf3b, nullptr, 0);
		inst->AddMember(0xf3c, nullptr, 0);
		//	TODO: unported 4 method handler(s) and 2 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_Pause_Statistics::Create();