class Gotopath_point : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		static Scriptbaked* inst = new Scriptbaked("Gotopath_point", "Node", false, false);
		
		inst->AddMember(0xf7, (char*)"2.000000", 0);
		inst->AddMember(0x11bb, (char*)"2", 0);
		
		inst->CalculateSize();
		
		return inst;
	};
};

Gotopath_point::Create();