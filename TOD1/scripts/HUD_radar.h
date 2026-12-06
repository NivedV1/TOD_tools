class HUD_radar : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("HUD_radar", "Node", false, false);
		
		inst->AddMember(0xecd, nullptr, 0);
		inst->AddMember(0xece, nullptr, 0);
		inst->AddMember(0xecf, nullptr, 0);
		inst->AddMember(0xed0, nullptr, 0);
		inst->AddMember(0xed1, nullptr, 0);
		inst->AddMember(0xed2, nullptr, 0);
		inst->AddMember(0xed3, nullptr, 0);
		inst->AddMember(0xed4, nullptr, 0);
		inst->AddMember(0xed5, nullptr, 0);
		inst->AddMember(0xed6, nullptr, 0);
		inst->AddMember(0xed7, nullptr, 0);
		inst->AddMember(0xed8, nullptr, 0);
		inst->AddMember(0xed9, nullptr, 0);
		inst->AddMember(0xeda, nullptr, 0);
		inst->AddMember(0xedb, nullptr, 0);
		inst->AddMember(0xedc, nullptr, 0);
		inst->AddMember(0xea1, nullptr, 0);
		inst->AddMember(0xea0, nullptr, 0);
		inst->AddMember(0xedd, nullptr, 0);
		inst->AddMember(0xede, nullptr, 0);
		inst->AddMember(0xedf, nullptr, 0);
		inst->AddMember(0xee0, (char*)"false", 0);
		inst->AddMember(0xee1, (char*)"true", 0);
		inst->AddMember(0xee2, nullptr, 0);
		inst->AddMember(0xee3, nullptr, 0);
		inst->AddMember(0xee4, nullptr, 0);
		inst->AddMember(0xee5, nullptr, 0);
		//	TODO: unported 10 method handler(s) and 24 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

HUD_radar::Create();