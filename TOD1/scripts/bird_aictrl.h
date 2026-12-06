class bird_aictrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("bird_aictrl", "Node", false, false);
		
		inst->AddMember(0x174e, nullptr, 0);
		inst->AddMember(0x64a, nullptr, 0);
		inst->AddMember(0x175a, (char*)"2.000000", 0);
		inst->AddMember(0x175b, nullptr, 0);
		inst->AddMember(0x1759, nullptr, 0);
		inst->AddMember(0x1757, nullptr, 0);
		inst->AddMember(0x1758, nullptr, 0);
		inst->AddMember(0xdec, nullptr, 0);
		inst->AddMember(0x175c, nullptr, 0);
		inst->AddMember(0x175d, nullptr, 0);
		inst->AddMember(0x175e, nullptr, 0);
		inst->AddMember(0x175f, nullptr, 0);
		inst->AddMember(0x1760, nullptr, 0);
		inst->AddMember(0x1761, nullptr, 0);
		inst->AddMember(0x1762, nullptr, 0);
		inst->AddMember(0x1763, nullptr, 0);
		inst->AddMember(0x1764, nullptr, 0);
		inst->AddMember(0x1765, nullptr, 0);
		inst->AddMember(0x1766, nullptr, 0);
		inst->AddMember(0x1767, nullptr, 0);
		inst->AddMember(0x1768, nullptr, 0);
		inst->AddMember(0x1769, nullptr, 0);
		inst->AddMember(0x5fa, nullptr, 0);
		inst->AddMember(0x619, (char*)"1.000000", 0);
		inst->AddMember(0x618, (char*)"0.000000", 0);
		//	TODO: unported 22 method handler(s) and 51 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

bird_aictrl::Create();