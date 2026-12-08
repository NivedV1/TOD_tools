class Tracking_Ctrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("Tracking_Ctrl", "Node", false, true);
		
		//	TODO: add members and methods to Tracking_Ctrl.
		
		inst->CalculateSize();
		
		return inst;
	};
};

Tracking_Ctrl::Create();