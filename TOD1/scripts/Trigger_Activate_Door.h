class Trigger_Activate_Door : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Trigger_Activate_Door", "Node", false, true);
		
		//	TODO: add members and methods to Trigger_Activate_Door.
		
		inst->CalculateSize();
		
		return inst;
	};
};

Trigger_Activate_Door::Create();