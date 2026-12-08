class target_system_probe : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("target_system_probe", "Node", false, true);
		
		//	TODO: add members and methods to target_system_probe.
		
		inst->CalculateSize();
		
		return inst;
	};
};

target_system_probe::Create();