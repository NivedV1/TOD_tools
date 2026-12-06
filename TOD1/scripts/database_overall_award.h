class database_overall_award : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_overall_award", "Node", false, false);
		
		inst->AddMember(0x85f, nullptr, 0);
		inst->AddMember(0x1411, nullptr, 0);
		inst->AddMember(0x1412, nullptr, 0);
		inst->AddMember(0x1413, nullptr, 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_overall_award::Create();