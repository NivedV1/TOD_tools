class Trigger_Root_Mission : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Root_Mission", "Node", false, false);
		
		//	TODO: add members and methods to Trigger_Root_Mission.
		
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Root_Mission::Create();