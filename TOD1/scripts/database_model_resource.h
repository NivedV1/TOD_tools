class database_model_resource : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_model_resource", "Node", false, false);
		
		inst->AddMember(0x373, (char*)"17", 0);
		inst->AddMember(0x36e, (char*)"1", 0);
		inst->AddMember(0x145d, (char*)"1", 0);
		inst->AddMember(0x145e, (char*)"0", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_model_resource::Create();