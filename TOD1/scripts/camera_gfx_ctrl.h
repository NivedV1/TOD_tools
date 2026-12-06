class camera_gfx_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("camera_gfx_ctrl", "Node", false, false);
		
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x1735, (char*)"0", 0);
		inst->AddMember(0x1736, (char*)"0.000000", 0);
		inst->AddMember(0x1737, (char*)"0.000000", 0);
		inst->AddMember(0x1738, nullptr, 0);
		inst->AddMember(0x1739, nullptr, 0);
		inst->AddMember(0x173a, nullptr, 0);
		inst->AddMember(0x173b, nullptr, 0);
		inst->AddMember(0x173c, (char*)"0.000000", 0);
		inst->AddMember(0x173d, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x173e, nullptr, 0);
		//	TODO: unported 6 method handler(s) and 3 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

camera_gfx_ctrl::Create();