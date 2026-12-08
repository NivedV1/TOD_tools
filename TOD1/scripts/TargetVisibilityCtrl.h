class TargetVisibilityCtrl : public Scriptbaked
{
public:
	static Scriptbaked* Create()
	{
		Scriptbaked* inst = new Scriptbaked("TargetVisibilityCtrl", "Node", false, true);
		
		//	TODO: add members and methods to TargetVisibilityCtrl.
		
		inst->CalculateSize();
		
		return inst;
	};
};

TargetVisibilityCtrl::Create();