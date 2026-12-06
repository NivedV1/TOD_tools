class MarcoDist : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("MarcoDist", "Node", false, false);
		
		inst->AddMember(0xaf3, (char*)"10.000000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

MarcoDist::Create();