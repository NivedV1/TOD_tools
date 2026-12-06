class database_settings_dict : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_settings_dict", "Node", false, false);
		
		inst->AddMember(0x5a8, (char*)"2", 0);
		inst->AddMember(0x5a9, (char*)"1", 0);
		inst->AddMember(0x5aa, (char*)"true", 0);
		inst->AddMember(0x5ab, (char*)"true", 0);
		inst->AddMember(0x5ac, (char*)"true", 0);
		inst->AddMember(0x5ad, (char*)"false", 0);
		inst->AddMember(0x5ae, (char*)"false", 0);
		inst->AddMember(0x5af, (char*)"false", 0);
		inst->AddMember(0x5b0, (char*)"1", 0);
		inst->AddMember(0x5b1, (char*)"1.000000", 0);
		inst->AddMember(0x5b2, (char*)"5.000000", 0);
		inst->AddMember(0x5a6, (char*)"1.000000", 0);
		inst->AddMember(0x5a7, (char*)"1.000000", 0);
		inst->AddMember(0x5a4, (char*)"1.000000", 0);
		inst->AddMember(0x5a5, (char*)"1.000000", 0);
		inst->AddMember(0x81f, (char*)"0", 0);
		inst->AddMember(0x375, (char*)"120", 0);
		inst->AddMember(0x376, (char*)"120", 0);
		inst->AddMember(0x377, (char*)"120", 0);
		inst->AddMember(0x378, (char*)"120", 0);
		inst->AddMember(0x379, (char*)"120", 0);
		inst->AddMember(0x37a, (char*)"120", 0);
		inst->AddMember(0x37b, (char*)"120", 0);
		inst->AddMember(0x37c, (char*)"120", 0);
		inst->AddMember(0x37d, (char*)"120", 0);
		inst->AddMember(0x37e, (char*)"120", 0);
		inst->AddMember(0x37f, (char*)"120", 0);
		inst->AddMember(0x380, (char*)"120", 0);
		inst->AddMember(0x381, (char*)"120", 0);
		inst->AddMember(0x382, (char*)"120", 0);
		inst->AddMember(0x383, (char*)"120", 0);
		inst->AddMember(0x384, (char*)"120", 0);
		inst->AddMember(0x385, (char*)"120", 0);
		inst->AddMember(0x386, (char*)"120", 0);
		inst->AddMember(0x387, (char*)"120", 0);
		inst->AddMember(0x388, (char*)"120", 0);
		inst->AddMember(0x389, (char*)"120", 0);
		inst->AddMember(0x38a, (char*)"120", 0);
		inst->AddMember(0x38b, (char*)"120", 0);
		inst->AddMember(0x38c, (char*)"120", 0);
		inst->AddMember(0x38d, (char*)"120", 0);
		inst->AddMember(0x38e, (char*)"120", 0);
		inst->AddMember(0x38f, (char*)"120", 0);
		inst->AddMember(0x390, (char*)"120", 0);
		inst->AddMember(0x391, (char*)"120", 0);
		inst->AddMember(0x392, (char*)"120", 0);
		inst->AddMember(0x393, (char*)"120", 0);
		inst->AddMember(0x394, (char*)"120", 0);
		inst->AddMember(0x395, (char*)"120", 0);
		inst->AddMember(0x396, (char*)"120", 0);
		inst->AddMember(0x397, (char*)"120", 0);
		inst->AddMember(0x398, (char*)"120", 0);
		inst->AddMember(0x399, (char*)"120", 0);
		inst->AddMember(0x39a, (char*)"120", 0);
		inst->AddMember(0x39b, (char*)"120", 0);
		inst->AddMember(0x39c, (char*)"120", 0);
		inst->AddMember(0x39d, (char*)"120", 0);
		inst->AddMember(0x39e, (char*)"120", 0);
		inst->AddMember(0x39f, (char*)"120", 0);
		inst->AddMember(0x3a0, (char*)"120", 0);
		inst->AddMember(0x3a1, (char*)"120", 0);
		inst->AddMember(0x3a2, (char*)"120", 0);
		inst->AddMember(0x3a3, (char*)"120", 0);
		inst->AddMember(0x3a4, (char*)"120", 0);
		inst->AddMember(0x3a5, (char*)"120", 0);
		inst->AddMember(0x3a6, (char*)"120", 0);
		inst->AddMember(0x3a7, (char*)"120", 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_settings_dict::Create();