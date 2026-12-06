class database_zap_type : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("database_zap_type", "Node", false, false);
		
		inst->AddMember(0xeb3, (char*)"0", 0);
		inst->AddMember(0x7f7, (char*)"-1", 0);
		inst->AddMember(0x7fa, (char*)"-1", 0);
		inst->AddMember(0x7f9, (char*)"-1", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

database_zap_type::Create();