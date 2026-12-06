class database_string_dict : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_string_dict", "Node", false, false);
		
		inst->AddMember(0x1399, (char*)"0", 0);
		inst->AddMember(0x139a, (char*)"0", 0);
		inst->AddMember(0x7ae, (char*)"0", 0);
		inst->AddMember(0x139b, (char*)"0", 0);
		inst->AddMember(0x139c, (char*)"0", 0);
		inst->AddMember(0x139d, (char*)"0", 0);
		inst->AddMember(0x11ba, (char*)"0", 0);
		inst->AddMember(0xdc7, (char*)"0", 0);
		inst->AddMember(0xe54, (char*)"0", 0);
		inst->AddMember(0xe53, (char*)"0", 0);
		inst->AddMember(0x139e, (char*)"0", 0);
		inst->AddMember(0xe47, (char*)"68", 0);
		inst->AddMember(0x103b, (char*)"0", 0);
		inst->AddMember(0x103c, (char*)"0", 0);
		inst->AddMember(0x105a, (char*)"0", 0);
		inst->AddMember(0x105c, (char*)"0", 0);
		inst->AddMember(0x139f, (char*)"33", 0);
		inst->AddMember(0x13a0, (char*)"0", 0);
		inst->AddMember(0xeb4, (char*)"0", 0);
		inst->AddMember(0xea3, (char*)"0", 0);
		inst->AddMember(0xea7, (char*)"0", 0);
		inst->AddMember(0xea9, (char*)"0", 0);
		inst->AddMember(0x13a1, (char*)"0", 0);
		inst->AddMember(0x13a2, (char*)"0", 0);
		inst->AddMember(0x105f, (char*)"0", 0);
		inst->AddMember(0x13a3, (char*)"0", 0);
		inst->AddMember(0x104c, (char*)"0", 0);
		inst->AddMember(0x13a4, (char*)"0", 0);
		inst->AddMember(0xebf, (char*)"0", 0);
		inst->AddMember(0x1045, (char*)"0", 0);
		inst->AddMember(0x13a5, (char*)"0", 0);
		inst->AddMember(0x1060, (char*)"0", 0);
		inst->AddMember(0x13a6, (char*)"0", 0);
		inst->AddMember(0xbf8, (char*)"0", 0);
		inst->AddMember(0xcb6, (char*)"0", 0);
		inst->AddMember(0x13a7, (char*)"0", 0);
		inst->AddMember(0x13a8, (char*)"0", 0);
		inst->AddMember(0xeb0, (char*)"0", 0);
		inst->AddMember(0xeb5, (char*)"0", 0);
		inst->AddMember(0x13a9, (char*)"0", 0);
		inst->AddMember(0x13aa, (char*)"0", 0);
		inst->AddMember(0x104f, (char*)"0", 0);
		inst->AddMember(0x1050, (char*)"0", 0);
		inst->AddMember(0x1051, (char*)"0", 0);
		inst->AddMember(0x1052, (char*)"0", 0);
		inst->AddMember(0xeac, (char*)"0", 0);
		inst->AddMember(0x13ab, (char*)"0", 0);
		inst->AddMember(0x13ac, (char*)"0", 0);
		inst->AddMember(0xc51, (char*)"0", 0);
		inst->AddMember(0xc52, (char*)"0", 0);
		inst->AddMember(0xec0, (char*)"0", 0);
		inst->AddMember(0xcc3, (char*)"0", 0);
		inst->AddMember(0xcc4, (char*)"0", 0);
		inst->AddMember(0x1043, (char*)"0", 0);
		inst->AddMember(0xeb2, (char*)"0", 0);
		inst->AddMember(0x13ad, (char*)"0", 0);
		inst->AddMember(0x13ae, (char*)"0", 0);
		inst->AddMember(0x13af, (char*)"0", 0);
		inst->AddMember(0x13b0, (char*)"0", 0);
		inst->AddMember(0x105e, (char*)"0", 0);
		inst->AddMember(0x1047, (char*)"0", 0);
		inst->AddMember(0x13b1, (char*)"0", 0);
		inst->AddMember(0x104d, (char*)"0", 0);
		inst->AddMember(0x104e, (char*)"0", 0);
		inst->AddMember(0x13b2, (char*)"0", 0);
		inst->AddMember(0x13b3, (char*)"0", 0);
		inst->AddMember(0xf3d, (char*)"0", 0);
		inst->AddMember(0xf3e, (char*)"0", 0);
		inst->AddMember(0x13b4, (char*)"0", 0);
		inst->AddMember(0x13b5, (char*)"0", 0);
		//	TODO: unported 1 method handler(s) and 1 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_string_dict::Create();