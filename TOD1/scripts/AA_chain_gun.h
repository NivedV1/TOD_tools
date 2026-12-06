class AA_chain_gun : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("AA_chain_gun", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"4", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x2a8, (char*)"2", 0);
		inst->AddMember(0x1294, (char*)"false", 0);
		inst->AddMember(0x1295, (char*)"100.000000", 0);
		inst->AddMember(0x7ea, (char*)"true", 0);
		inst->AddMember(0x625, nullptr, 0);
		inst->AddMember(0x372, nullptr, 0);
		inst->AddMember(0xbd1, nullptr, 0);
		inst->AddMember(0x1296, nullptr, 0);
		inst->AddMember(0x1297, nullptr, 0);
		inst->AddMember(0x1298, nullptr, 0);
		inst->AddMember(0x1299, nullptr, 0);
		inst->AddMember(0x129a, nullptr, 0);
		inst->AddMember(0x129b, nullptr, 0);
		inst->AddMember(0x129c, nullptr, 0);
		inst->AddMember(0x129d, nullptr, 0);
		inst->AddMember(0x129e, nullptr, 0);
		inst->AddMember(0x129f, nullptr, 0);
		inst->AddMember(0x7d7, nullptr, 0);
		inst->AddMember(0x12a0, nullptr, 0);
		inst->AddMember(0x12a1, nullptr, 0);
		inst->AddMember(0x12a2, nullptr, 0);
		inst->AddMember(0x12a3, nullptr, 0);
		inst->AddMember(0x12a4, nullptr, 0);
		inst->AddMember(0x12a5, nullptr, 0);
		inst->AddMember(0x12a6, nullptr, 0);
		inst->AddMember(0x12a7, nullptr, 0);
		inst->AddMember(0x12a8, nullptr, 0);
		inst->AddMember(0xa5c, nullptr, 0);
		inst->AddMember(0x12a9, nullptr, 0);
		inst->AddMember(0x12aa, nullptr, 0);
		inst->AddMember(0x12ab, nullptr, 0);
		inst->AddMember(0x12ac, nullptr, 0);
		inst->AddMember(0x12ad, nullptr, 0);
		inst->AddMember(0xe4d, nullptr, 0);
		inst->AddMember(0x12ae, nullptr, 0);
		inst->AddMember(0x1132, nullptr, 0);
		inst->AddMember(0x1155, nullptr, 0);
		inst->AddMember(0x1134, nullptr, 0);
		inst->AddMember(0x1d9, nullptr, 0);
		inst->AddMember(0x1138, nullptr, 0);
		inst->AddMember(0x1156, nullptr, 0);
		inst->AddMember(0x12af, nullptr, 0);
		inst->AddMember(0x12b0, nullptr, 0);
		inst->AddMember(0x12b1, nullptr, 0);
		//	TODO: unported 11 method handler(s) and 13 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

AA_chain_gun::Create();