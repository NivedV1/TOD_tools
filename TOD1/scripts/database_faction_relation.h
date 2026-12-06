class database_faction_relation : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_faction_relation", "Node", false, false);
		
		inst->AddMember(0x2a8, nullptr, 0);
		inst->AddMember(0x9e9, nullptr, 0);
		inst->AddMember(0x9ea, nullptr, 0);
		inst->AddMember(0x9eb, nullptr, 0);
		inst->AddMember(0x9ec, nullptr, 0);
		inst->AddMember(0x9ed, nullptr, 0);
		inst->AddMember(0x9ee, nullptr, 0);
		inst->AddMember(0x9ef, nullptr, 0);
		inst->AddMember(0x9f0, nullptr, 0);
		inst->AddMember(0x9f1, nullptr, 0);
		inst->AddMember(0x9f2, nullptr, 0);
		inst->AddMember(0x9f3, nullptr, 0);
		inst->AddMember(0x9f4, nullptr, 0);
		inst->AddMember(0x9f5, nullptr, 0);
		inst->AddMember(0x9f6, nullptr, 0);
		inst->AddMember(0x9f7, nullptr, 0);
		inst->AddMember(0x9f8, nullptr, 0);
		inst->AddMember(0x9f9, nullptr, 0);
		inst->AddMember(0x9fb, nullptr, 0);
		inst->AddMember(0x9fa, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_faction_relation::Create();