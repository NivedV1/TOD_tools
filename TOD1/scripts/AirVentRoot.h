class AirVentRoot : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("AirVentRoot", "Node", false, false);
		
		inst->AddMember(0x9c3, nullptr, 0);
		inst->AddMember(0x9d6, (char*)"5.000000", 0);
		inst->AddMember(0x9d9, (char*)"5.000000", 0);
		inst->AddMember(0x9d7, (char*)"10.000000", 0);
		inst->AddMember(0x9d8, (char*)"10.000000", 0);
		inst->AddMember(0x9da, (char*)"10.000000", 0);
		inst->AddMember(0x9db, (char*)"10.000000", 0);
		inst->AddMember(0x105, (char*)"25.000000", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

AirVentRoot::Create();