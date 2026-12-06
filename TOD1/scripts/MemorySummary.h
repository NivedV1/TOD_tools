class MemorySummary : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("MemorySummary", "Node", false, false);
		
		inst->AddMember(0xc11, nullptr, 0);
		inst->AddMember(0xc10, nullptr, 0);
		inst->AddMember(0xc12, (char*)"-1", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

MemorySummary::Create();