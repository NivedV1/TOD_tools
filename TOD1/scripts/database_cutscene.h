class database_cutscene : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_cutscene", "Node", false, false);
		
		inst->AddMember(0x148a, (char*)"0", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_cutscene::Create();