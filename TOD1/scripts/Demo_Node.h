class Demo_Node : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Demo_Node", "Node", false, false);
		
		inst->AddMember(0x1331, nullptr, 0);
		inst->AddMember(0x1332, nullptr, 0);
		inst->AddMember(0x8b, nullptr, 0);
		inst->AddMember(0x1333, nullptr, 0);
		inst->AddMember(0x1334, nullptr, 0);
		inst->AddMember(0x9b, nullptr, 0);
		inst->AddMember(0x1335, (char*)"0", 0);
		inst->AddMember(0x1336, (char*)"false", 0);
		inst->AddMember(0x93, nullptr, 0);
		inst->AddMember(0x1337, (char*)"0", 0);
		inst->AddMember(0xe3f, nullptr, 0);
		inst->AddMember(0x1338, nullptr, 0);
		inst->AddMember(0xa3, nullptr, 0);
		inst->AddMember(0xe44, nullptr, 0);
		inst->AddMember(0xe43, nullptr, 0);
		inst->AddMember(0x1339, nullptr, 0);
		inst->AddMember(0x133a, nullptr, 0);
		inst->AddMember(0x133b, nullptr, 0);
		inst->AddMember(0x133c, nullptr, 0);
		inst->AddMember(0x5b9, nullptr, 0);
		inst->AddMember(0x3a8, nullptr, 0);
		inst->AddMember(0x3a9, nullptr, 0);
		inst->AddMember(0x3ad, nullptr, 0);
		inst->AddMember(0x3ae, nullptr, 0);
		inst->AddMember(0x133d, (char*)"0.100000", 0);
		inst->AddMember(0x133e, (char*)"0.100000", 0);
		inst->AddMember(0x10e, (char*)"0.100000", 0);
		inst->AddMember(0x133f, nullptr, 0);
		inst->AddMember(0x1340, nullptr, 0);
		inst->AddMember(0x1341, nullptr, 0);
		inst->AddMember(0x1342, (char*)"0", 0);
		inst->AddMember(0x1343, nullptr, 0);
		inst->AddMember(0x1344, nullptr, 0);
		inst->AddMember(0xb31, nullptr, 0);
		inst->AddMember(0x1345, nullptr, 0);
		//	TODO: unported 7 method handler(s) and 6 local(s) and field_60 handler (binary-only function addresses).
		
		inst->CalculateSize();
		
		return inst;
	};
};

Demo_Node::Create();