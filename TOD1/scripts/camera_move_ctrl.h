class camera_move_ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("camera_move_ctrl", "Node", false, false);
		
		inst->AddMember(0xbe9, nullptr, 0);
		inst->AddMember(0x949, nullptr, 0);
		inst->AddMember(0xbe8, nullptr, 0);
		inst->AddMember(0x16d0, nullptr, 0);
		inst->AddMember(0x1719, nullptr, 0);
		inst->AddMember(0x5f9, nullptr, 0);
		inst->AddMember(0x171a, (char*)"0.600000", 0);
		inst->AddMember(0x176, nullptr, 0);
		inst->AddMember(0x171b, (char*)"0.100000", 0);
		inst->AddMember(0x171c, nullptr, 0);
		inst->AddMember(0x171d, (char*)"0.000000", 0);
		inst->AddMember(0x8cd, (char*)"0.000000", 0);
		inst->AddMember(0x171e, (char*)"false", 0);
		inst->AddMember(0x171f, (char*)"0", 0);
		inst->AddMember(0x1720, (char*)"0.000000", 0);
		inst->AddMember(0x1721, (char*)"0.000000", 0);
		inst->AddMember(0x1722, (char*)"0", 0);
		inst->AddMember(0x1723, (char*)"0.000000 0.000000 0.000000", 0);
		inst->AddMember(0x1240, nullptr, 0);
		inst->AddMember(0x1724, nullptr, 0);
		inst->AddMember(0x1725, nullptr, 0);
		inst->AddMember(0x1726, nullptr, 0);
		inst->AddMember(0x16d9, (char*)"false", 0);
		inst->AddMember(0x1727, nullptr, 0);
		inst->AddMember(0x1226, nullptr, 0);
		inst->AddMember(0x1728, nullptr, 0);
		inst->AddMember(0x1729, (char*)"0.000000", 0);
		inst->AddMember(0x172a, (char*)"true", 0);
		inst->AddMember(0x172b, (char*)"true", 0);
		inst->AddMember(0x172c, (char*)"false", 0);
		inst->AddMember(0x172d, (char*)"0.000000", 0);
		inst->AddMember(0x172e, (char*)"0.000000", 0);
		inst->AddMember(0x172f, (char*)"0.750000", 0);
		inst->AddMember(0x1140, nullptr, 0);
		inst->AddMember(0x1730, (char*)"0", 0);
		inst->AddMember(0x1731, nullptr, 0);
		inst->AddMember(0x1732, nullptr, 0);
		inst->AddMember(0x1733, nullptr, 0);
		inst->AddMember(0x1734, (char*)"false", 0);
		inst->AddMember(0xadf, nullptr, 0);
		inst->AddMember(0x674, (char*)"false", 0);
		inst->AddMember(0x1668, (char*)"false", 0);
		//	TODO: unported 13 method handler(s) and 5 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

camera_move_ctrl::Create();